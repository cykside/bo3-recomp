//! The relay as the game sees it: the real program on a real socket, spoken to
//! as a copy would. The packet layouts are written out here on purpose, so that
//! a change to src/protocol.rs that the game would feel fails here.

use std::io::{Read, Write};
use std::net::{SocketAddr, TcpStream, UdpSocket};
use std::process::{Child, Command, Stdio};
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, AtomicU16, AtomicU64, Ordering};
use std::thread;
use std::time::{Duration, Instant};

const MAGIC: u32 = 0x4D573252;
const PROTOCOL: u16 = 3;
const MW2: (u32, u32) = (0x41560817, 136);
const MW3: (u32, u32) = (0x415608CB, 1);
const HELLO: u8 = 1;
const WELCOME: u8 = 2;
const REFUSED: u8 = 3;
const ALIVE: u8 = 4;
const TO: u8 = 5;
const ALL: u8 = 6;
const FROM: u8 = 7;
const UNKNOWN: u8 = 8;
const BYE: u8 = 9;
const CHALLENGE: u8 = 10;
const ADVERTISE: u8 = 11;
const SEARCH: u8 = 12;
const RESULTS: u8 = 13;
const PING: u8 = 14;
const PONG: u8 = 15;
const FILE_ASK: u8 = 16;
const FILE_CHUNK: u8 = 17;

const ROOM: u32 = 0x1000001A;
const WAIT_A_SEARCH: Duration = Duration::from_millis(950);

static NEXT_PORT: AtomicU16 = AtomicU16::new(0);
static NEXT_PING: AtomicU64 = AtomicU64::new(1);

struct Relay {
    child: Child,
    port: u16,
    status: u16,
}

impl Relay {
    fn start(arguments: &[&str]) -> Relay {
        // Below the range clients' own ports come from: a port merely found
        // free can go to another test's client before the relay binds it.
        let base = 20000 + (std::process::id() % 240) as u16 * 50;
        let place = NEXT_PORT.fetch_add(2, Ordering::Relaxed);
        let (port, status) = (base + place, base + place + 1);
        let child = Command::new(env!("CARGO_BIN_EXE_mw2-relay"))
            .args(["--port", &port.to_string(), "--status-port", &status.to_string()])
            .args(arguments)
            .env_remove("MW2_RELAY_PASSWORD")
            .stdout(Stdio::null())
            .spawn()
            .unwrap();
        let relay = Relay { child, port, status };
        let end = Instant::now() + Duration::from_secs(5);
        while TcpStream::connect(("127.0.0.1", status)).is_err() {
            assert!(Instant::now() < end, "the relay did not start");
            thread::sleep(Duration::from_millis(10));
        }
        relay
    }

    fn status(&self) -> String {
        // The relay answers a connection when it sees it and waits for no
        // request. One that gets there after the answer, from a test that
        // lost its processor in between, has the connection cut, which on
        // Windows loses the answer: it is asked for again.
        let end = Instant::now() + Duration::from_secs(5);
        loop {
            let mut stream = TcpStream::connect(("127.0.0.1", self.status)).unwrap();
            let mut text = String::new();
            if stream.write_all(b"GET / HTTP/1.0\r\n\r\n").is_ok() && stream.read_to_string(&mut text).is_ok() {
                return text;
            }
            assert!(Instant::now() < end, "the status page does not answer");
        }
    }
}

impl Drop for Relay {
    fn drop(&mut self) {
        let _ = self.child.kill();
        let _ = self.child.wait();
    }
}

#[derive(Clone)]
struct Packet {
    kind: u8,
    peer: u64,
    token: u64,
    body: Vec<u8>,
}

fn header(kind: u8, peer: u64, token: u64) -> Vec<u8> {
    let mut bytes = MAGIC.to_be_bytes().to_vec();
    bytes.extend([kind, 0, 0, 0]);
    bytes.extend(peer.to_be_bytes());
    bytes.extend(token.to_be_bytes());
    bytes
}

fn hello_body(protocol: u16, password: &[u8]) -> Vec<u8> {
    hello_of(protocol, MW2, password)
}

fn hello_of(protocol: u16, (title, version): (u32, u32), password: &[u8]) -> Vec<u8> {
    let mut body = protocol.to_be_bytes().to_vec();
    body.extend([0, 0]);
    body.extend(title.to_be_bytes());
    body.extend(version.to_be_bytes());
    let mut field = [0; 64];
    field[..password.len()].copy_from_slice(password);
    body.extend(field);
    body
}

struct Client {
    socket: Arc<UdpSocket>,
    token: u64,
    id: u64,
    sequence: u32,
    search: u32,
    quiet: Arc<AtomicBool>,
}

impl Client {
    fn socket(relay: &Relay) -> UdpSocket {
        let socket = UdpSocket::bind("127.0.0.1:0").unwrap();
        socket.connect(("127.0.0.1", relay.port)).unwrap();
        socket
    }

    fn try_join(relay: &Relay, password: &[u8], protocol: u16) -> Result<Client, String> {
        Client::try_hello(relay, &hello_body(protocol, password))
    }

    fn join_as(relay: &Relay, realm: (u32, u32)) -> Client {
        Client::try_hello(relay, &hello_of(PROTOCOL, realm, b"")).unwrap()
    }

    fn try_hello(relay: &Relay, hello: &[u8]) -> Result<Client, String> {
        let socket = Arc::new(Client::socket(relay));
        let mut client = Client {
            socket,
            token: 0,
            id: 0,
            sequence: 0,
            search: 0,
            quiet: Arc::new(AtomicBool::new(false)),
        };
        for _ in 0..20 {
            client.say(HELLO, 0, hello);
            match client.next(Duration::from_millis(300)) {
                Some(Packet { kind: CHALLENGE, token, .. }) => client.token = token,
                Some(Packet { kind: WELCOME, peer, .. }) => {
                    client.id = peer;
                    let (socket, quiet, token) = (client.socket.clone(), client.quiet.clone(), client.token);
                    thread::spawn(move || {
                        while !quiet.load(Ordering::Relaxed) {
                            let _ = socket.send(&header(ALIVE, 0, token));
                            thread::sleep(Duration::from_secs(1));
                        }
                    });
                    return Ok(client);
                }
                Some(Packet { kind: REFUSED, body, .. }) => return Err(String::from_utf8(body).unwrap()),
                _ => {}
            }
        }
        Err("no answer".into())
    }

    fn join(relay: &Relay) -> Client {
        Client::try_join(relay, b"", PROTOCOL).unwrap()
    }

    fn say(&self, kind: u8, peer: u64, body: &[u8]) {
        let mut packet = header(kind, peer, self.token);
        packet.extend(body);
        self.socket.send(&packet).unwrap();
    }

    fn next(&self, within: Duration) -> Option<Packet> {
        self.socket.set_read_timeout(Some(within.max(Duration::from_millis(1)))).unwrap();
        let mut bytes = [0; 70000];
        let size = self.socket.recv(&mut bytes).ok()?;
        assert!(size >= 24);
        assert_eq!(u32::from_be_bytes(bytes[0..4].try_into().unwrap()), MAGIC);
        Some(Packet {
            kind: bytes[4],
            peer: u64::from_be_bytes(bytes[8..16].try_into().unwrap()),
            token: u64::from_be_bytes(bytes[16..24].try_into().unwrap()),
            body: bytes[24..size].to_vec(),
        })
    }

    fn expect(&self, kind: u8, within: Duration) -> Option<Packet> {
        let end = Instant::now() + within;
        while Instant::now() < end {
            if let Some(packet) = self.next(end - Instant::now())
                && packet.kind == kind
            {
                return Some(packet);
            }
        }
        None
    }

    /// Returns once the relay has handled all that was sent to it before: it
    /// takes its packets one at a time, in the order they came, so its Pong
    /// to a Ping sent now comes after them. For a copy the test expects
    /// nothing else for meanwhile, since what comes before the Pong is read
    /// past.
    fn caught_up(&self) {
        let number = NEXT_PING.fetch_add(1, Ordering::Relaxed);
        // Asked again when no answer comes: a Ping above what the copy may
        // send is dropped like any other packet.
        for _ in 0..40 {
            self.say(PING, number, &[]);
            let end = Instant::now() + Duration::from_millis(250);
            while let Some(pong) = self.expect(PONG, end.saturating_duration_since(Instant::now())) {
                if pong.peer == number {
                    return;
                }
            }
        }
        panic!("the relay answers no Ping");
    }

    fn advert(&mut self, session: u8, open: u32, numbers: &[(u32, u32)], rtt: u16) {
        self.sequence += 1;
        self.advert_numbered(self.sequence, session, open, numbers, rtt, 1);
    }

    fn advert_numbered(&self, sequence: u32, session: u8, open: u32, numbers: &[(u32, u32)], rtt: u16, is_open: u8) {
        let mut body = sequence.to_be_bytes().to_vec();
        body.extend(rtt.to_be_bytes());
        body.extend([is_open, numbers.len() as u8]);
        body.extend([session; 60]);
        for slots in [open, 0, 1, 0] {
            body.extend(slots.to_be_bytes());
        }
        for (id, value) in numbers {
            body.extend(id.to_be_bytes());
            body.extend(value.to_be_bytes());
        }
        self.say(ADVERTISE, 0, &body);
    }

    /// The listings found, as (host, first byte of the session, open, rtt);
    /// None without an answer.
    fn find(&mut self, room: u32, wants: &[(u32, u32, u8)], most: u16) -> Option<Vec<(u64, u8, u32, u16)>> {
        self.search += 1;
        let mut body = self.search.to_be_bytes().to_vec();
        body.extend(room.to_be_bytes());
        body.extend(most.to_be_bytes());
        body.extend((wants.len() as u16).to_be_bytes());
        for (id, value, at_least) in wants {
            body.extend(id.to_be_bytes());
            body.extend(value.to_be_bytes());
            body.extend([*at_least, 0, 0, 0]);
        }
        self.say(SEARCH, 0, &body);
        let end = Instant::now() + Duration::from_secs(1);
        let (mut found, mut total) = (std::collections::BTreeMap::new(), None);
        while Instant::now() < end && total.is_none_or(|total| found.len() < total) {
            let Some(packet) = self.next(end - Instant::now()) else { continue };
            if packet.kind != RESULTS {
                continue;
            }
            assert!(packet.body.len() + 24 <= 1200, "a page must fit a datagram nothing splits");
            let page = &packet.body;
            if u32::from_be_bytes(page[0..4].try_into().unwrap()) != self.search {
                continue;
            }
            total = Some(u16::from_be_bytes(page[4..6].try_into().unwrap()) as usize);
            let first = u16::from_be_bytes(page[6..8].try_into().unwrap()) as usize;
            let count = u16::from_be_bytes(page[8..10].try_into().unwrap()) as usize;
            assert_eq!(page.len(), 12 + count * 88);
            for i in 0..count {
                let one = &page[12 + i * 88..12 + (i + 1) * 88];
                found.insert(
                    first + i,
                    (
                        u64::from_be_bytes(one[0..8].try_into().unwrap()),
                        one[8],
                        u32::from_be_bytes(one[68..72].try_into().unwrap()),
                        u16::from_be_bytes(one[84..86].try_into().unwrap()),
                    ),
                );
            }
        }
        total.map(|_| found.into_values().collect())
    }

    fn leave(&self) {
        self.quiet.store(true, Ordering::Relaxed);
        self.say(BYE, 0, &[]);
    }
}

impl Drop for Client {
    fn drop(&mut self) {
        self.quiet.store(true, Ordering::Relaxed);
    }
}

fn pause() {
    thread::sleep(Duration::from_millis(100));
}

/// How many packets of a flood go out before the relay is waited for. A relay
/// that gets no processor for a moment has only its socket's buffer for what
/// comes, and what does not fit there is lost before the relay counts it. A
/// Linux container gives it 208 KB, and counts a packet of a few hundred
/// bytes as 1.3 KB at most: 64 of them take two fifths of it, or less.
const AT_ONCE: usize = 64;
/// The same for the largest packets sent here, of 3 KB, which Linux counts as
/// 4.3 KB: 16 of them take a third of its buffer, and 48 of the 64 KB that
/// Windows gives.
const LARGE_AT_ONCE: usize = 16;

/// A flood of `count` packets, each sent by `send`, which is given its number
/// from 1, that is never more than `at_once` packets ahead of the relay:
/// `caught_up` returns once the relay has handled what was sent. So all of
/// them reach the relay, however small its buffer and however few processors
/// it shares with the test, and it has handled them all when this returns.
fn flood(count: usize, at_once: usize, mut send: impl FnMut(usize), caught_up: impl Fn()) {
    for sent in 1..=count {
        send(sent);
        if sent % at_once == 0 || sent == count {
            caught_up();
        }
    }
}

/// Client::caught_up for where no copy's Ping would pass, all of them together
/// having sent more than they may: a Hello without its token is answered with
/// a Challenge, whoever sends it. From a port of its own each time, so that an
/// answer that comes late is not taken for the next one.
fn caught_up_without_a_copy(relay: &Relay) {
    let socket = Client::socket(relay);
    socket.set_read_timeout(Some(Duration::from_millis(250))).unwrap();
    let mut hello = header(HELLO, 0, 0);
    hello.extend(hello_body(PROTOCOL, b""));
    let mut answer = [0; 64];
    // Asked again when no answer comes: an address may send only so many
    // Hellos, and those of the copies that joined count.
    for _ in 0..40 {
        socket.send(&hello).unwrap();
        if socket.recv(&mut answer).is_ok_and(|size| size >= 24 && answer[4] == CHALLENGE) {
            return;
        }
    }
    panic!("the relay answers no Hello");
}

const NUMBERS: [(u32, u32); 6] =
    [(0x800B, 1), (0x800A, 1), (6, 1), (0x10000014, 136), (0x10000017, 1), (ROOM, 8)];

fn wants() -> Vec<(u32, u32, u8)> {
    NUMBERS.iter().map(|&(id, value)| if id == ROOM { (id, 2, 1) } else { (id, value, 0) }).collect()
}

#[test]
fn nothing_is_kept_for_a_hello_without_its_token() {
    let relay = Relay::start(&[]);
    let socket = Client::socket(&relay);
    let mut hello = header(HELLO, 0, 0);
    hello.extend(hello_body(PROTOCOL, b""));
    socket.send(&hello).unwrap();
    socket.set_read_timeout(Some(Duration::from_secs(1))).unwrap();
    let mut answer = [0; 2000];
    let size = socket.recv(&mut answer).unwrap();
    assert_eq!(answer[4], CHALLENGE);
    assert!(size <= hello.len(), "nothing larger than what came from an address not checked");
    assert!(relay.status().contains("\"copies\":[]"));
}

#[test]
fn a_hello_of_the_wrong_size_gets_nothing() {
    let relay = Relay::start(&[]);
    let socket = Client::socket(&relay);
    let mut hello = header(HELLO, 0, 0);
    hello.extend([0; 10]);
    socket.send(&hello).unwrap();
    socket.set_read_timeout(Some(Duration::from_millis(300))).unwrap();
    assert!(socket.recv(&mut [0; 2000]).is_err());
}

#[test]
fn refuses_with_a_reason() {
    let relay = Relay::start(&["--password", "secret", "--per-address", "2"]);
    assert_eq!(Client::try_join(&relay, b"", PROTOCOL).err().unwrap(), "a password is needed");
    assert_eq!(Client::try_join(&relay, b"nope", PROTOCOL).err().unwrap(), "wrong password");
    let other = Client::try_join(&relay, b"secret", 1).err().unwrap();
    assert!(other.contains("this relay speaks protocol 3, the game 1"), "{other}");
    let _a = Client::try_join(&relay, b"secret", PROTOCOL).unwrap();
    let _b = Client::try_join(&relay, b"secret", PROTOCOL).unwrap();
    assert_eq!(Client::try_join(&relay, b"secret", PROTOCOL).err().unwrap(), "too many players from this address");
}

#[test]
fn says_when_it_is_full() {
    let relay = Relay::start(&["--max", "1"]);
    let _a = Client::join(&relay);
    assert_eq!(Client::try_join(&relay, b"", PROTOCOL).err().unwrap(), "the relay is full");
}

#[test]
fn hands_packets_on_and_stamps_the_sender() {
    let relay = Relay::start(&[]);
    let (a, b, c) = (Client::join(&relay), Client::join(&relay), Client::join(&relay));
    assert_eq!(a.id >> 48, 0);
    a.say(TO, b.id, b"to b");
    let got = b.expect(FROM, Duration::from_secs(1)).unwrap();
    assert_eq!((got.peer, got.body.as_slice()), (a.id, &b"to b"[..]));
    a.say(ALL, 0, b"to all");
    for other in [&b, &c] {
        let got = other.expect(FROM, Duration::from_secs(1)).unwrap();
        assert_eq!((got.peer, got.body.as_slice()), (a.id, &b"to all"[..]));
    }
    assert!(a.expect(FROM, Duration::from_millis(200)).is_none(), "All is not for the sender");
    a.say(TO, 0x1234, b"to nobody");
}

#[test]
fn a_wrong_token_is_dropped() {
    let relay = Relay::start(&[]);
    let (mut a, b) = (Client::join(&relay), Client::join(&relay));
    let token = a.token;
    a.token ^= 1;
    a.say(TO, b.id, b"forged");
    a.say(BYE, 0, &[]);
    a.token = token;
    assert!(b.expect(FROM, Duration::from_millis(300)).is_none());
    a.say(TO, b.id, b"still here");
    assert!(b.expect(FROM, Duration::from_secs(1)).is_some());
}

#[test]
fn a_stranger_is_told_to_say_hello() {
    let relay = Relay::start(&[]);
    let socket = Client::socket(&relay);
    socket.send(&header(ALIVE, 0, 0)).unwrap();
    socket.set_read_timeout(Some(Duration::from_secs(1))).unwrap();
    let mut answer = [0; 100];
    socket.recv(&mut answer).unwrap();
    assert_eq!(answer[4], UNKNOWN);
    socket.send(&header(BYE, 0, 0)).unwrap();
    socket.set_read_timeout(Some(Duration::from_millis(200))).unwrap();
    assert!(socket.recv(&mut answer).is_err(), "a Bye from nobody gets nothing");
}

#[test]
fn a_copy_gets_its_id_back() {
    let relay = Relay::start(&[]);
    let a = Client::join(&relay);
    let again = Client { socket: Arc::new(Client::socket(&relay)), token: 0, id: 0, sequence: 0, search: 0, quiet: Arc::new(AtomicBool::new(false)) };
    a.leave();
    pause();
    let mut token = 0;
    for _ in 0..5 {
        let mut hello = header(HELLO, a.id, token);
        hello.extend(hello_body(PROTOCOL, b""));
        again.socket.send(&hello).unwrap();
        match again.next(Duration::from_millis(300)).unwrap() {
            Packet { kind: CHALLENGE, token: given, .. } => token = given,
            Packet { kind: WELCOME, peer, .. } => {
                assert_eq!(peer, a.id);
                return;
            }
            _ => {}
        }
    }
    panic!("no Welcome");
}

#[test]
fn ping_comes_back_with_its_number() {
    let relay = Relay::start(&[]);
    let a = Client::join(&relay);
    a.say(PING, 1234, &[]);
    assert_eq!(a.expect(PONG, Duration::from_secs(1)).unwrap().peer, 1234);
}

#[test]
fn finds_what_fits() {
    let relay = Relay::start(&[]);
    let (mut a, mut b) = (Client::join(&relay), Client::join(&relay));
    assert_eq!(b.find(1, &[], 50), Some(vec![]), "nothing listed still answers");
    thread::sleep(WAIT_A_SEARCH);
    a.advert(0xA1, 8, &NUMBERS, 30);
    pause();
    assert_eq!(b.find(2, &wants(), 50), Some(vec![(a.id, 0xA1, 8, 30)]));
    assert_eq!(a.find(2, &wants(), 50), Some(vec![]), "a copy never finds itself");
    thread::sleep(WAIT_A_SEARCH);
    for wanted in [(0x10000014, 137, 0), (6, 2, 0), (ROOM, 9, 1), (0x7777, 1, 0)] {
        assert_eq!(b.find(1, &[wanted], 50), Some(vec![]));
        thread::sleep(WAIT_A_SEARCH);
    }
    assert_eq!(b.find(9, &[], 50), Some(vec![]), "no open slots");
    assert!(relay.status().contains("\"refusedBy\":{\"0x00007777\":1}"), "{}", relay.status());
}

#[test]
fn one_search_a_second() {
    let relay = Relay::start(&[]);
    let mut a = Client::join(&relay);
    assert!(a.find(1, &[], 50).is_some());
    let started = Instant::now();
    a.search += 1;
    a.say(SEARCH, 0, &[&a.search.to_be_bytes()[..], &[0; 8]].concat());
    assert!(a.expect(RESULTS, Duration::from_millis(300)).is_none());
    thread::sleep(WAIT_A_SEARCH.saturating_sub(started.elapsed()));
    assert!(a.find(1, &[], 50).is_some());
}

#[test]
fn a_late_packet_undoes_nothing() {
    let relay = Relay::start(&[]);
    let (mut a, mut b) = (Client::join(&relay), Client::join(&relay));
    a.advert(0xA1, 8, &[], 1);
    a.advert_numbered(a.sequence - 1, 0xA2, 8, &[], 1, 1);
    pause();
    assert_eq!(b.find(0, &[], 50).unwrap()[0].1, 0xA1);
}

#[test]
fn a_listing_goes_with_a_withdrawal_or_its_copy() {
    let relay = Relay::start(&[]);
    let (mut a, mut b, mut c) = (Client::join(&relay), Client::join(&relay), Client::join(&relay));
    a.advert(0xA1, 8, &[], 70);
    c.advert(0xC1, 8, &[], 10);
    pause();
    let hosts = |found: Vec<(u64, u8, u32, u16)>| found.into_iter().map(|one| one.0).collect::<Vec<_>>();
    assert_eq!(hosts(b.find(0, &[], 50).unwrap()), [c.id, a.id], "nearest first");
    thread::sleep(WAIT_A_SEARCH);
    a.sequence += 1;
    a.advert_numbered(a.sequence, 0, 0, &[], 0, 0);
    pause();
    assert_eq!(hosts(b.find(0, &[], 50).unwrap()), [c.id]);
    thread::sleep(WAIT_A_SEARCH);
    c.leave();
    pause();
    assert_eq!(b.find(0, &[], 50), Some(vec![]));
}

#[test]
fn bad_listings_are_dropped() {
    let relay = Relay::start(&[]);
    let (mut a, mut b) = (Client::join(&relay), Client::join(&relay));
    a.advert(0xA1, 8, &[], 1);
    let too_many: Vec<(u32, u32)> = (0..33).map(|i| (i, i)).collect();
    a.advert(0xA2, 8, &too_many, 1);
    let mut cut = 99u32.to_be_bytes().to_vec();
    cut.extend([0, 0, 1, 2]);
    cut.extend([0xA3; 60]);
    a.say(ADVERTISE, 0, &cut);
    let mut short = 100u32.to_be_bytes().to_vec();
    short.extend([0; 10]);
    a.say(ADVERTISE, 0, &short);
    pause();
    assert_eq!(b.find(0, &[], 50).unwrap()[0].1, 0xA1);
}

#[test]
fn pages_a_long_answer_and_takes_no_more_than_asked() {
    let relay = Relay::start(&["--sessions-per-address", "16"]);
    let mut b = Client::join(&relay);
    let mut crowd: Vec<Client> = (0..14).map(|_| Client::join(&relay)).collect();
    for (i, copy) in crowd.iter_mut().enumerate() {
        copy.advert(i as u8 + 1, 8, &[], i as u16 + 1);
    }
    thread::sleep(Duration::from_millis(200));
    let found = b.find(0, &[], 50).unwrap();
    assert_eq!(found.iter().map(|one| one.3).collect::<Vec<_>>(), (1..=14).collect::<Vec<_>>());
    thread::sleep(WAIT_A_SEARCH);
    assert_eq!(b.find(0, &[], 3).unwrap().len(), 3);
}

#[test]
fn a_copy_gone_quiet_is_forgotten_with_its_listing() {
    let relay = Relay::start(&[]);
    let (mut a, mut b) = (Client::join(&relay), Client::join(&relay));
    a.advert(0xA1, 8, &[], 1);
    pause();
    a.quiet.store(true, Ordering::Relaxed);
    thread::sleep(Duration::from_secs(12));
    assert_eq!(b.find(0, &[], 50), Some(vec![]));
    a.say(PING, 1, &[]);
    assert!(a.expect(UNKNOWN, Duration::from_secs(1)).is_some(), "a forgotten copy is told so");
}

#[test]
fn gives_the_playlists_with_chunks_lost() {
    let file: Vec<u8> = (0..130000u32).map(|i| (i % 251) as u8).collect();
    let dir = std::env::temp_dir().join(format!("mw2-relay-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let path = dir.join("playlists");
    std::fs::write(&path, &file).unwrap();
    let relay = Relay::start(&["--playlists", path.to_str().unwrap()]);
    let a = Client::join(&relay);
    let (mut held, mut asked): (Vec<u8>, u32) = (Vec::new(), 0);
    while held.len() < file.len() {
        asked += 1;
        a.say(FILE_ASK, 0, &(held.len() as u32).to_be_bytes());
        let Some(chunk) = a.expect(FILE_CHUNK, Duration::from_millis(300)) else { continue };
        if asked % 3 == 0 {
            continue; // lost on the way
        }
        assert_eq!(u32::from_be_bytes(chunk.body[0..4].try_into().unwrap()) as usize, file.len());
        assert_eq!(u32::from_be_bytes(chunk.body[4..8].try_into().unwrap()) as usize, held.len());
        assert!(chunk.body.len() - 8 <= 1024);
        held.extend(&chunk.body[8..]);
    }
    assert!(held == file);
    a.say(FILE_ASK, 0, &(file.len() as u32 + 1).to_be_bytes());
    assert!(a.expect(FILE_CHUNK, Duration::from_millis(200)).is_none(), "past the end gets nothing");
    let _ = std::fs::remove_dir_all(dir);
}

#[test]
fn says_it_has_no_playlists() {
    let relay = Relay::start(&[]);
    let a = Client::join(&relay);
    a.say(FILE_ASK, 0, &0u32.to_be_bytes());
    let chunk = a.expect(FILE_CHUNK, Duration::from_secs(1)).unwrap();
    assert_eq!(chunk.body, [0; 8]);
}

#[test]
fn random_packets_stop_nothing() {
    let relay = Relay::start(&[]);
    let (attacker, a, mut b) = (Client::join(&relay), Client::join(&relay), Client::join(&relay));
    let stranger = Client::socket(&relay);
    let mut state = 0x2545F4914F6CDD1Du64;
    let mut next = || {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        state
    };
    for round in 0..30000u64 {
        let size = (next() % 300) as usize;
        let mut body: Vec<u8> = (0..size).map(|_| next() as u8).collect();
        if round % 2 == 0 {
            // Real headers of every kind, whose bodies are nonsense.
            let kind = 1 + (next() % 20) as u8;
            let mut packet = header(kind, next() % 4, attacker.token);
            packet.append(&mut body);
            attacker.socket.send(&packet).unwrap();
        } else {
            let mut packet = header((next() % 256) as u8, next(), next());
            packet.truncate((next() % 25) as usize);
            packet.append(&mut body);
            let _ = stranger.send(&packet);
        }
        // No faster than the relay takes them, so that it reads them all
        // and loses none before it does.
        if (round + 1) % AT_ONCE as u64 == 0 {
            a.caught_up();
        }
    }
    a.caught_up();
    while b.next(Duration::from_millis(1)).is_some() {}
    a.say(TO, b.id, b"after");
    assert!(b.expect(FROM, Duration::from_secs(2)).is_some(), "the relay no longer hands packets on");
    thread::sleep(WAIT_A_SEARCH);
    assert!(b.find(0, &[], 50).is_some());
    assert!(relay.status().starts_with("HTTP/1.0 200 OK"));
}

// The signal is the one a Linux container or systemd stops the relay with.
#[cfg(unix)]
#[test]
fn stops_on_sigterm_and_logs_to_a_file() {
    let dir = std::env::temp_dir().join(format!("mw2-relay-log-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let path = dir.join("relay.log");
    let mut relay = Relay::start(&["--log-file", path.to_str().unwrap()]);
    let a = Client::join(&relay);
    a.leave();
    pause();
    Command::new("kill").arg(relay.child.id().to_string()).status().unwrap();
    let end = Instant::now() + Duration::from_secs(3);
    while relay.child.try_wait().unwrap().is_none() {
        assert!(Instant::now() < end, "still running");
        thread::sleep(Duration::from_millis(20));
    }
    let log = std::fs::read_to_string(&path).unwrap();
    assert!(log.contains("joined ("), "{log}");
    assert!(log.contains("left ("), "{log}");
    assert!(log.contains("stopped"), "{log}");
    let _ = std::fs::remove_dir_all(dir);
}

#[test]
fn refuses_bad_options() {
    let run = |arguments: &[&str]| {
        Command::new(env!("CARGO_BIN_EXE_mw2-relay"))
            .args(arguments)
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status()
            .unwrap()
            .code()
            .unwrap()
    };
    assert_eq!(run(&["--port"]), 2);
    assert_eq!(run(&["--port", "0"]), 2);
    assert_eq!(run(&["--port", "70000"]), 2);
    assert_eq!(run(&["--max", "0"]), 2);
    assert_eq!(run(&["--what", "1"]), 2);
    assert_eq!(run(&["--stats-every", "0"]), 2);
    assert_eq!(run(&["--password", &"x".repeat(64)]), 1);
    assert_eq!(run(&["--playlists", "/nowhere/at/all"]), 1);
}

#[test]
fn the_status_page_is_json() {
    let relay = Relay::start(&[]);
    let mut a = Client::join(&relay);
    a.advert(0xA1, 8, &NUMBERS, 5);
    pause();
    let text = relay.status();
    let body = text.split("\r\n\r\n").nth(1).unwrap();
    let status: serde_json::Value = serde_json::from_str(body).unwrap();
    assert_eq!(status["protocol"], 3);
    assert_eq!(status["public"], true);
    assert_eq!(status["copies"][0]["title"], "41560817");
    assert_eq!(status["copies"][0]["version"], 136);
    assert_eq!(status["sessions"][0]["title"], "41560817");
    assert_eq!(status["copies"][0]["id"], format!("{:012x}", a.id));
    assert_eq!(status["sessions"][0]["openPublic"], 8);
    assert_eq!(status["sessions"][0]["attributes"]["0x1000001a"], 8);
    let _: SocketAddr = status["copies"][0]["address"].as_str().unwrap().parse().unwrap();
}

/// The public counts as the server in front asks for them: copies and listings
/// counted by game, a title that is no released game in the total alone, no
/// id or address anywhere, the site alone allowed to read them from a script.
#[test]
fn the_live_counts_say_how_many_and_nothing_else() {
    // A port of the same range as Relay::start's, so no other relay of these tests has it.
    let stats = 20000 + (std::process::id() % 240) as u16 * 50 + NEXT_PORT.fetch_add(2, Ordering::Relaxed);
    let relay = Relay::start(&["--stats-port", &stats.to_string(), "--stats-every", "1"]);
    let mut host = Client::join_as(&relay, MW3);
    let _player = Client::join_as(&relay, MW3);
    let _probe = Client::join_as(&relay, (0xFFFFFFFF, 0));
    host.advert(0xA1, 8, &NUMBERS, 5);
    host.caught_up();
    let ask = |request: &str| {
        let mut stream = TcpStream::connect(("127.0.0.1", stats)).unwrap();
        stream.write_all(request.as_bytes()).unwrap();
        let mut text = String::new();
        stream.read_to_string(&mut text).unwrap();
        text
    };
    let get = "GET /stats HTTP/1.1\r\nHost: mw3.yassin.app\r\nX-Forwarded-For: 203.0.113.9\r\n\r\n";
    let end = Instant::now() + Duration::from_secs(5);
    let (head, page) = loop {
        let text = ask(get);
        let (head, body) = text.split_once("\r\n\r\n").unwrap();
        let page: serde_json::Value = serde_json::from_str(body).unwrap();
        if page["total"]["players"] == 3 {
            break (head.to_string(), page);
        }
        assert!(Instant::now() < end, "the counts were not sampled again: {page}");
        thread::sleep(Duration::from_millis(300));
    };
    assert!(head.starts_with("HTTP/1.1 200 OK\r\n"), "{head}");
    assert!(head.contains("\r\nAccess-Control-Allow-Origin: https://yassin.app\r\n"), "{head}");
    assert!(head.contains("\r\nCache-Control: public, max-age=30\r\n"), "{head}");
    assert_eq!(page["games"][0]["game"], "mw3");
    assert_eq!(page["games"][0]["players"], 2);
    assert_eq!(page["games"][0]["lobbies"], 1);
    assert_eq!(page["games"][0]["peakToday"], 2);
    assert_eq!(page["games"][1]["players"], 0);
    let text = page.to_string();
    for secret in [format!("{:012x}", host.id), "127.0.0.1".to_string(), "203.0.113.9".to_string(), "ffffffff".to_string()] {
        assert!(!text.contains(&secret), "the page says {secret}: {text}");
    }
    assert!(ask("POST /stats HTTP/1.1\r\nContent-Length: 0\r\n\r\n").starts_with("HTTP/1.1 405"));
    assert!(ask("GET / HTTP/1.1\r\n\r\n").starts_with("HTTP/1.1 404"));
}

fn status_of(relay: &Relay) -> serde_json::Value {
    let text = relay.status();
    serde_json::from_str(text.split("\r\n\r\n").nth(1).unwrap()).unwrap()
}

/// How many packets of this kind come until none has for 300 ms.
fn count(client: &Client, kind: u8) -> usize {
    let mut got = 0;
    while let Some(packet) = client.next(Duration::from_millis(300)) {
        got += usize::from(packet.kind == kind);
    }
    got
}

#[test]
fn a_public_relay_takes_anyone() {
    for arguments in [&["--public"][..], &[]] {
        let relay = Relay::start(arguments);
        Client::try_join(&relay, b"", PROTOCOL).unwrap();
        Client::try_join(&relay, b"whatever it was told", PROTOCOL).unwrap();
        assert_eq!(status_of(&relay)["public"], true);
        assert_eq!(status_of(&relay)["copies"].as_array().unwrap().len(), 2);
    }
    let relay = Relay::start(&["--password", "secret"]);
    assert_eq!(status_of(&relay)["public"], false);
}

#[test]
fn public_with_a_password_does_not_start() {
    let run = |arguments: &[&str], password: Option<&str>| {
        let mut command = Command::new(env!("CARGO_BIN_EXE_mw2-relay"));
        command.args(arguments).env_remove("MW2_RELAY_PASSWORD").stdout(Stdio::null()).stderr(Stdio::null());
        if let Some(password) = password {
            command.env("MW2_RELAY_PASSWORD", password);
        }
        command.status().unwrap().code().unwrap()
    };
    assert_eq!(run(&["--public", "--password", "secret"], None), 1);
    assert_eq!(run(&["--public"], Some("secret")), 1);
    assert_eq!(run(&["--public", "--port"], None), 2);
}

#[test]
fn a_public_relay_still_challenges() {
    let relay = Relay::start(&["--public"]);
    let socket = Client::socket(&relay);
    let mut hello = header(HELLO, 0, 0x1234_5678);
    hello.extend(hello_body(PROTOCOL, b""));
    socket.send(&hello).unwrap();
    socket.set_read_timeout(Some(Duration::from_secs(1))).unwrap();
    let mut answer = [0; 2000];
    socket.recv(&mut answer).unwrap();
    assert_eq!(answer[4], CHALLENGE, "a token it did not give is no token");
    assert!(relay.status().contains("\"copies\":[]"));
}

#[test]
fn a_game_of_the_protocol_before_is_told_so() {
    let relay = Relay::start(&[]);
    let mut old = 2u16.to_be_bytes().to_vec();
    old.extend([0; 66]);
    let why = Client::try_hello(&relay, &old).err().unwrap();
    assert!(why.contains("this relay speaks protocol 3, the game 2"), "{why}");
}

#[test]
fn titles_never_meet() {
    let relay = Relay::start(&[]);
    let (mut mw2, mut a, mut b) =
        (Client::join_as(&relay, MW2), Client::join_as(&relay, MW3), Client::join_as(&relay, MW3));
    let mut later = Client::join_as(&relay, (MW3.0, MW3.1 + 1));
    a.say(ALL, 0, b"to all");
    assert_eq!(b.expect(FROM, Duration::from_secs(1)).unwrap().peer, a.id);
    a.say(TO, mw2.id, b"to another title");
    a.say(TO, later.id, b"to another version");
    a.say(TO, b.id, b"to b");
    assert_eq!(b.expect(FROM, Duration::from_secs(1)).unwrap().body, b"to b");
    assert_eq!(count(&mw2, FROM), 0, "another title hears nothing");
    assert_eq!(count(&later, FROM), 0, "another version hears nothing");

    mw2.advert(0xA2, 8, &[], 1);
    later.advert(0xA4, 8, &[], 1);
    pause();
    assert_eq!(b.find(0, &[], 50), Some(vec![]), "another title's sessions are not listed");
    a.advert(0xA3, 8, &[], 1);
    pause();
    thread::sleep(WAIT_A_SEARCH);
    assert_eq!(b.find(0, &[], 50), Some(vec![(a.id, 0xA3, 8, 1)]));
    assert_eq!(mw2.find(0, &[], 50), Some(vec![]));
    assert_eq!(later.find(0, &[], 50), Some(vec![]));
    let status = status_of(&relay);
    let titles: Vec<&str> =
        status["copies"].as_array().unwrap().iter().map(|copy| copy["title"].as_str().unwrap()).collect();
    assert_eq!(titles.iter().filter(|title| **title == "415608cb").count(), 3);
    assert_eq!(titles.iter().filter(|title| **title == "41560817").count(), 1);
}

#[test]
fn each_title_gets_its_own_playlists() {
    let dir = std::env::temp_dir().join(format!("mw2-relay-titles-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let (for_mw2, for_others) = (dir.join("mw2"), dir.join("others"));
    std::fs::write(&for_mw2, [1; 100]).unwrap();
    std::fs::write(&for_others, [2; 200]).unwrap();
    let total = |client: &Client| {
        client.say(FILE_ASK, 0, &0u32.to_be_bytes());
        let chunk = client.expect(FILE_CHUNK, Duration::from_secs(1)).unwrap();
        (u32::from_be_bytes(chunk.body[0..4].try_into().unwrap()), chunk.body.get(8).copied())
    };
    let named = format!("41560817={}", for_mw2.to_str().unwrap());
    {
        let relay = Relay::start(&["--playlists", &named, "--playlists", for_others.to_str().unwrap()]);
        assert_eq!(total(&Client::join_as(&relay, MW2)), (100, Some(1)));
        assert_eq!(total(&Client::join_as(&relay, MW3)), (200, Some(2)));
    }
    let relay = Relay::start(&["--playlists", &named]);
    assert_eq!(total(&Client::join_as(&relay, MW2)), (100, Some(1)));
    assert_eq!(total(&Client::join_as(&relay, MW3)), (0, None), "a title without a file has none");
    let _ = std::fs::remove_dir_all(dir);
}

#[test]
fn a_copy_sends_no_faster_than_allowed() {
    let relay = Relay::start(&["--rate", "20"]);
    let (a, b, witness) = (Client::join(&relay), Client::join(&relay), Client::join(&relay));
    flood(200, AT_ONCE, |_| a.say(TO, b.id, b"fast"), || witness.caught_up());
    let got = count(&b, FROM);
    assert!((20..=60).contains(&got), "{got} of 200 came through: twice the rate at once, then the rate");
    assert!(status_of(&relay)["dropped"]["copyRate"].as_u64().unwrap() >= 140);
    thread::sleep(Duration::from_secs(1));
    b.say(TO, a.id, b"another copy is not held back");
    assert!(a.expect(FROM, Duration::from_secs(1)).is_some());
    a.say(TO, b.id, b"and the first is taken again");
    assert!(b.expect(FROM, Duration::from_secs(1)).is_some());
}

#[test]
fn an_all_costs_what_it_sends() {
    let relay = Relay::start(&["--rate", "10"]);
    let crowd: Vec<Client> = (0..5).map(|_| Client::join(&relay)).collect();
    for _ in 0..10 {
        crowd[0].say(ALL, 0, b"everyone");
    }
    // 20 at once, 4 for each All.
    let got = count(&crowd[1], FROM);
    assert!((4..=6).contains(&got), "{got} of 10");
}

#[test]
fn all_copies_together_send_no_faster_than_allowed() {
    let relay = Relay::start(&["--total-rate", "20"]);
    let (a, b, c) = (Client::join(&relay), Client::join(&relay), Client::join(&relay));
    flood(200, AT_ONCE, |sent| [&a, &b][sent % 2].say(TO, c.id, b"fast"), || caught_up_without_a_copy(&relay));
    let got = count(&c, FROM);
    assert!((20..=60).contains(&got), "{got} of 200 came through");
    assert!(status_of(&relay)["dropped"]["allRate"].as_u64().unwrap() >= 140);
}

#[test]
fn a_packet_too_large_is_dropped() {
    for (arguments, most) in [(&[][..], 2048), (&["--max-payload", "600"], 600)] {
        let relay = Relay::start(arguments);
        let (a, b) = (Client::join(&relay), Client::join(&relay));
        a.say(TO, b.id, &vec![7; most + 1]);
        a.say(ALL, 0, &vec![7; most + 1]);
        assert_eq!(count(&b, FROM), 0);
        a.say(TO, b.id, &vec![7; most]);
        assert_eq!(b.expect(FROM, Duration::from_secs(1)).unwrap().body.len(), most);
        assert_eq!(status_of(&relay)["dropped"]["tooLarge"], 2);
    }
}

#[test]
fn strangers_get_few_answers_and_keep_nobody_out() {
    let relay = Relay::start(&[]);
    let a = Client::join(&relay);
    let stranger = Client { socket: Arc::new(Client::socket(&relay)), token: 0, id: 0, sequence: 0, search: 0, quiet: Arc::new(AtomicBool::new(false)) };
    flood(300, AT_ONCE, |_| stranger.say(ALIVE, 0, &[]), || a.caught_up());
    let unknown = count(&stranger, UNKNOWN);
    assert!((1..=20).contains(&unknown), "{unknown} answers to 300 packets");
    flood(300, AT_ONCE, |_| stranger.say(HELLO, 0, &hello_body(PROTOCOL, b"")), || a.caught_up());
    let challenges = count(&stranger, CHALLENGE);
    assert!((1..=60).contains(&challenges), "{challenges} answers to 300 Hellos");
    assert!(status_of(&relay)["dropped"]["strangers"].as_u64().unwrap() >= 500);
    assert_eq!(status_of(&relay)["copies"].as_array().unwrap().len(), 1, "nothing is kept for them");
    // The copies already here are not held back, and one more still joins.
    let b = Client::join(&relay);
    a.say(TO, b.id, b"still here");
    assert!(b.expect(FROM, Duration::from_secs(1)).is_some());
}

#[test]
fn a_forged_token_costs_the_copy_nothing() {
    let relay = Relay::start(&["--rate", "20"]);
    let (mut a, b, witness) = (Client::join(&relay), Client::join(&relay), Client::join(&relay));
    let token = a.token;
    a.token ^= 1;
    flood(300, AT_ONCE, |_| a.say(TO, b.id, b"forged"), || witness.caught_up());
    a.token = token;
    assert_eq!(count(&b, FROM), 0);
    for _ in 0..30 {
        a.say(TO, b.id, b"its own");
    }
    assert!(count(&b, FROM) >= 30);
}

#[test]
fn an_address_lists_only_so_many_sessions() {
    let relay = Relay::start(&["--sessions-per-address", "2"]);
    let mut hosts: Vec<Client> = (0..3).map(|_| Client::join(&relay)).collect();
    let mut b = Client::join(&relay);
    for (i, host) in hosts.iter_mut().enumerate() {
        host.advert(i as u8 + 1, 8, &[], i as u16 + 1);
        pause();
    }
    assert_eq!(b.find(0, &[], 50).unwrap().iter().map(|one| one.1).collect::<Vec<_>>(), [1, 2]);
    // One withdrawn makes room for another.
    hosts[0].sequence += 1;
    hosts[0].advert_numbered(hosts[0].sequence, 0, 0, &[], 0, 0);
    pause();
    hosts[2].advert(3, 8, &[], 3);
    pause();
    thread::sleep(WAIT_A_SEARCH);
    assert_eq!(b.find(0, &[], 50).unwrap().iter().map(|one| one.1).collect::<Vec<_>>(), [2, 3]);
}

#[test]
fn a_copy_lists_no_faster_than_allowed() {
    let relay = Relay::start(&[]);
    let a = Client::join(&relay);
    flood(100, AT_ONCE, |sent| a.advert_numbered(sent as u32, 0xA1, 8, &NUMBERS, 5, 1), || a.caught_up());
    let status = status_of(&relay);
    assert!(status["dropped"]["adverts"].as_u64().unwrap() >= 80, "{status}");
    assert_eq!(status["sessions"].as_array().unwrap().len(), 1);
}

#[test]
fn searches_dropped_are_counted() {
    let relay = Relay::start(&[]);
    let mut a = Client::join(&relay);
    assert!(a.find(0, &[], 50).is_some());
    for _ in 0..10 {
        a.say(SEARCH, 0, &[0; 12]);
    }
    pause();
    assert_eq!(status_of(&relay)["dropped"]["searches"], 10);
}

#[test]
fn a_flood_does_not_fill_the_log() {
    let dir = std::env::temp_dir().join(format!("mw2-relay-flood-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let path = dir.join("relay.log");
    let relay = Relay::start(&["--log-file", path.to_str().unwrap()]);
    let (a, b) = (Client::join(&relay), Client::join(&relay));
    flood(500, LARGE_AT_ONCE, |_| a.say(TO, b.id, &[7; 3000]), || b.caught_up());
    let dropped = status_of(&relay)["dropped"]["tooLarge"].as_u64().unwrap();
    assert_eq!(dropped, 500, "every packet of the flood reaches the relay");
    let log = std::fs::read_to_string(&path).unwrap();
    assert_eq!(log.matches("dropped a packet from").count(), 20, "{log}");
    // After the ten seconds the lines held back are counted, once.
    thread::sleep(Duration::from_secs(11));
    let log = std::fs::read_to_string(&path).unwrap();
    let held = format!("{} more lines about limits not logged", dropped - 20);
    assert_eq!(log.matches(&held).count(), 1, "{log}");
    drop(relay);
    let _ = std::fs::remove_dir_all(dir);
}

#[test]
fn the_status_page_answers_on_this_machine_alone() {
    let relay = Relay::start(&[]);
    // Any other address of this machine: the one a socket to the outside has.
    let probe = UdpSocket::bind("0.0.0.0:0").unwrap();
    if probe.connect("192.0.2.1:9").is_err() {
        return;
    }
    let SocketAddr::V4(own) = probe.local_addr().unwrap() else { return };
    if own.ip().is_loopback() || own.ip().is_unspecified() {
        return;
    }
    let there = SocketAddr::from((*own.ip(), relay.status));
    assert!(TcpStream::connect_timeout(&there, Duration::from_millis(500)).is_err());
}
