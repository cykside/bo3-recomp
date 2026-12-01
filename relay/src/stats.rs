//! How many play, for anyone to read (GET /stats): for each released game,
//! the copies connected now, the sessions listed for matchmaking, and the
//! most copies connected at once today and yesterday (UTC days), plus the same
//! for all titles together. It holds counts and nothing else: no id, address,
//! name or time of anyone's join. The counts are sampled every --stats-every
//! seconds (30), so the page does not say when one player came or went more
//! closely than that, and they start again from nothing when the relay does.
//!
//! It listens on 127.0.0.1 unless told otherwise, in plain HTTP, behind the
//! same server as the reports (perf.rs): that one holds the certificate and
//! says who asked in X-Forwarded-For, which only the rate limit uses.

use crate::limits::{Addresses, Bucket, Rate};
use crate::log::log;
use crate::perf::{Answer, PATIENCE, Request, heard, said};
use serde_json::{Value, json};
use std::net::{IpAddr, TcpListener};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};
use time::OffsetDateTime;

/// The games whose counts are shown by name: the titles of yassin.app/ports
/// (the page shows each once it is released). Every other title, a probe's
/// among them, counts in the total alone.
pub const GAMES: &[(u32, &str, &str)] = &[
    (0x415608CB, "mw3", "Modern Warfare 3"),
    (0x41560817, "mw2", "Modern Warfare 2"),
    (0x415607E6, "cod4", "Call of Duty 4: Modern Warfare"),
    (0x41560914, "aw", "Advanced Warfare"),
    (0x4156091D, "bo3", "Black Ops III"),
    (0x4156081C, "waw", "World at War"),
    (0x41560855, "bo1", "Black Ops"),
    (0x415608FC, "ghosts", "Ghosts"),
];
/// How often the counts are sampled unless --stats-every says otherwise.
pub const EVERY: Duration = Duration::from_secs(30);
/// How long a browser or a cache may keep an answer.
const KEPT_FOR_SECONDS: u64 = 30;
/// The only page that may read the counts from a script.
const ORIGIN: &str = "https://yassin.app";
/// Requests from one address: ten at once, then one every ten seconds; the
/// dashboard asks once a minute.
const FROM_ONE: Rate = Rate { a_second: 0.1, at_once: 10.0 };
/// Requests from everyone: twenty a second, a hundred at once.
const FROM_ALL: Rate = Rate { a_second: 20.0, at_once: 100.0 };
const MOST_ADDRESSES: usize = 4096;

#[derive(Clone, Copy, Default, Debug, PartialEq)]
struct Counts {
    players: usize,
    lobbies: usize,
    peak_today: usize,
    peak_yesterday: usize,
}

impl Counts {
    fn json(&self) -> Value {
        json!({
            "players": self.players,
            "lobbies": self.lobbies,
            "peakToday": self.peak_today,
            "peakYesterday": self.peak_yesterday,
        })
    }
}

pub struct Stats {
    every: Duration,
    day: i64,
    sampled: i64,
    games: [Counts; GAMES.len()],
    total: Counts,
}

fn slot(title: u32) -> Option<usize> {
    GAMES.iter().position(|(id, _, _)| *id == title)
}

fn date(day: i64) -> String {
    match OffsetDateTime::from_unix_timestamp(day.saturating_mul(86400)) {
        Ok(at) => format!("{:04}-{:02}-{:02}", at.year(), u8::from(at.month()), at.day()),
        Err(_) => String::new(),
    }
}

impl Stats {
    pub fn new(every: Duration) -> Stats {
        Stats { every, day: i64::MIN, sampled: 0, games: [Counts::default(); GAMES.len()], total: Counts::default() }
    }

    /// One sample at `unix` (seconds since 1970): the title of each copy
    /// connected and of each session listed. A new UTC day moves today's
    /// peaks to yesterday's, or to nothing when a whole day was missed.
    pub fn sample(&mut self, copies: impl Iterator<Item = u32>, lobbies: impl Iterator<Item = u32>, unix: i64) {
        let day = unix.div_euclid(86400);
        if day != self.day {
            let next = self.day.checked_add(1) == Some(day);
            for counts in self.games.iter_mut().chain(std::iter::once(&mut self.total)) {
                counts.peak_yesterday = if next { counts.peak_today } else { 0 };
                counts.peak_today = 0;
            }
            self.day = day;
        }
        for counts in self.games.iter_mut().chain(std::iter::once(&mut self.total)) {
            counts.players = 0;
            counts.lobbies = 0;
        }
        for title in copies {
            self.total.players += 1;
            if let Some(game) = slot(title).and_then(|at| self.games.get_mut(at)) {
                game.players += 1;
            }
        }
        for title in lobbies {
            self.total.lobbies += 1;
            if let Some(game) = slot(title).and_then(|at| self.games.get_mut(at)) {
                game.lobbies += 1;
            }
        }
        for counts in self.games.iter_mut().chain(std::iter::once(&mut self.total)) {
            counts.peak_today = counts.peak_today.max(counts.players);
        }
        self.sampled = unix;
    }

    /// The counts as the page says them.
    pub fn json(&self) -> String {
        let games: Vec<Value> = GAMES
            .iter()
            .zip(&self.games)
            .map(|((_, game, name), counts)| {
                let mut entry = counts.json();
                entry["game"] = (*game).into();
                entry["name"] = (*name).into();
                entry
            })
            .collect();
        json!({
            "v": 1,
            "sampled": self.sampled,
            "every": self.every.as_secs(),
            "day": date(self.day),
            "games": games,
            "total": self.total.json(),
        })
        .to_string()
    }
}

/// The rate limits of the page.
pub struct Askers {
    one: Addresses,
    all: Bucket,
}

impl Askers {
    pub fn new(now: Instant) -> Result<Askers, String> {
        Ok(Askers { one: Addresses::new(FROM_ONE, MOST_ADDRESSES)?, all: Bucket::full(FROM_ALL, now) })
    }
}

/// The answer to `request`, given the counts last published.
pub fn answer(request: &Request, peer: IpAddr, askers: &mut Askers, counts: &str, now: Instant) -> Answer {
    match (request.method.as_str(), request.path.as_str()) {
        ("GET", "/stats") => {
            if !askers.one.lets(&request.sender(peer), now) || !askers.all.take(FROM_ALL, 1.0, now) {
                return Answer::refusal(429, "too many requests; try again in a minute");
            }
            if counts.is_empty() {
                return Answer::refusal(503, "no counts yet");
            }
            Answer::json(200, counts)
        }
        (_, "/stats") => Answer::refusal(405, "not that method"),
        _ => Answer::refusal(404, "nothing here"),
    }
}

/// The headers of an answer: one with the counts may be kept for as long as
/// they stay the same; a refusal may not. Both may be read by the site's page.
pub fn headers(status: u16) -> String {
    let cache = if status == 200 { format!("public, max-age={KEPT_FOR_SECONDS}") } else { "no-store".to_string() };
    format!("Cache-Control: {cache}\r\nAccess-Control-Allow-Origin: {ORIGIN}\r\n")
}

/// Answers one client after another, on a thread of its own, with what the
/// relay last published in `counts`.
pub fn serve(listening: TcpListener, counts: Arc<Mutex<String>>, mut askers: Askers) {
    log!("live counts: served; no address is kept or logged");
    for client in listening.incoming() {
        let Ok(mut client) = client else { continue };
        let Ok(peer) = client.peer_addr() else { continue };
        if client.set_read_timeout(Some(PATIENCE)).is_err() || client.set_write_timeout(Some(PATIENCE)).is_err() {
            continue;
        }
        let answer = match heard(&mut client) {
            Ok(request) => {
                let published = counts.lock().map(|held| held.clone()).unwrap_or_default();
                answer(&request, peer.ip(), &mut askers, &published, Instant::now())
            }
            Err(answer) => answer,
        };
        said(&mut client, &answer, &headers(answer.status));
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::Ipv4Addr;

    const MW3: u32 = 0x415608CB;
    const MW2: u32 = 0x41560817;
    const PROBE: u32 = 0xFFFFFFFF;
    const DAY: i64 = 20423 * 86400; // 2025-12-01 00:00 UTC
    const HOME: IpAddr = IpAddr::V4(Ipv4Addr::LOCALHOST);

    fn of(stats: &Stats) -> Value {
        serde_json::from_str(&stats.json()).unwrap()
    }

    fn get(path: &str, from: &str) -> Request {
        Request { method: "GET".into(), path: path.into(), forwarded: Some(from.into()), body: Vec::new() }
    }

    #[test]
    fn counts_each_game_and_the_total_and_nothing_else() {
        let mut stats = Stats::new(EVERY);
        stats.sample([MW3, MW3, MW2, PROBE].into_iter(), [MW3].into_iter(), DAY + 60);
        let page = of(&stats);
        assert_eq!(page["games"][0]["game"], "mw3");
        assert_eq!(page["games"][0]["players"], 2);
        assert_eq!(page["games"][0]["lobbies"], 1);
        assert_eq!(page["games"][1]["players"], 1);
        let names: Vec<&str> = page["games"].as_array().unwrap().iter().map(|g| g["game"].as_str().unwrap()).collect();
        assert_eq!(names[..5], ["mw3", "mw2", "cod4", "aw", "bo3"]);
        assert!(names.len() >= 5 && names.iter().all(|n| !n.is_empty()));
        assert_eq!(page["games"][2]["players"], 0, "a game nobody plays is still listed");
        assert_eq!(page["games"].as_array().unwrap().len(), GAMES.len());
        assert_eq!(page["total"]["players"], 4, "the probe counts in the total alone");
        assert_eq!(page["day"], "2025-12-01");
        assert_eq!(page["every"], 30);
        let keys: Vec<&String> = page["games"][0].as_object().unwrap().keys().collect();
        assert_eq!(keys, ["game", "lobbies", "name", "peakToday", "peakYesterday", "players"]);
        assert!(!stats.json().contains("ffffffff"), "unknown titles are not named");
    }

    #[test]
    fn the_peak_holds_until_the_day_ends_and_becomes_yesterdays() {
        let mut stats = Stats::new(EVERY);
        stats.sample([MW3, MW3, MW3].into_iter(), std::iter::empty(), DAY + 100);
        stats.sample([MW3].into_iter(), std::iter::empty(), DAY + 130);
        let page = of(&stats);
        assert_eq!(page["games"][0]["players"], 1);
        assert_eq!(page["games"][0]["peakToday"], 3);
        assert_eq!(page["total"]["peakToday"], 3);

        stats.sample([MW3, MW3].into_iter(), std::iter::empty(), DAY + 86400 + 5);
        let page = of(&stats);
        assert_eq!(page["games"][0]["peakToday"], 2, "who is on at midnight counts for the new day");
        assert_eq!(page["games"][0]["peakYesterday"], 3);
        assert_eq!(page["day"], "2025-12-02");

        // A whole day without a sample (the relay was down): yesterday is unknown, so nothing.
        stats.sample(std::iter::empty(), std::iter::empty(), DAY + 3 * 86400);
        let page = of(&stats);
        assert_eq!(page["games"][0]["peakYesterday"], 0);
        assert_eq!(page["games"][0]["peakToday"], 0);
    }

    #[test]
    fn the_total_peak_is_of_one_moment_not_a_sum_of_peaks() {
        let mut stats = Stats::new(EVERY);
        stats.sample([MW3, MW3].into_iter(), std::iter::empty(), DAY + 1);
        stats.sample([MW2, MW2].into_iter(), std::iter::empty(), DAY + 31);
        let page = of(&stats);
        assert_eq!(page["games"][0]["peakToday"], 2);
        assert_eq!(page["games"][1]["peakToday"], 2);
        assert_eq!(page["total"]["peakToday"], 2);
    }

    #[test]
    fn answers_get_only_and_limits_each_address() {
        let now = Instant::now();
        let mut askers = Askers::new(now).unwrap();
        let counts = Stats::new(EVERY).json();
        assert_eq!(answer(&get("/stats", "203.0.113.1"), HOME, &mut askers, &counts, now).status, 200);
        assert_eq!(answer(&get("/stats", "203.0.113.1"), HOME, &mut askers, "", now).status, 503);
        let post = Request { method: "POST".into(), ..get("/stats", "203.0.113.1") };
        assert_eq!(answer(&post, HOME, &mut askers, &counts, now).status, 405);
        assert_eq!(answer(&get("/perf", "203.0.113.1"), HOME, &mut askers, &counts, now).status, 404);
        for _ in 2..10 {
            assert_eq!(answer(&get("/stats", "203.0.113.1"), HOME, &mut askers, &counts, now).status, 200);
        }
        assert_eq!(answer(&get("/stats", "203.0.113.1"), HOME, &mut askers, &counts, now).status, 429);
        assert_eq!(answer(&get("/stats", "203.0.113.2"), HOME, &mut askers, &counts, now).status, 200, "another address");
        let later = now + Duration::from_secs(10);
        assert_eq!(answer(&get("/stats", "203.0.113.1"), HOME, &mut askers, &counts, later).status, 200, "one every 10 s");
    }

    #[test]
    fn everyone_together_is_limited_too() {
        let now = Instant::now();
        let mut askers = Askers::new(now).unwrap();
        let counts = Stats::new(EVERY).json();
        let ok = (0..150)
            .filter(|n| answer(&get("/stats", &format!("198.51.100.{n}")), HOME, &mut askers, &counts, now).status == 200)
            .count();
        assert_eq!(ok, 100);
    }

    #[test]
    fn only_the_site_may_read_it_and_only_the_counts_are_cached() {
        assert_eq!(headers(200), "Cache-Control: public, max-age=30\r\nAccess-Control-Allow-Origin: https://yassin.app\r\n");
        assert!(headers(429).starts_with("Cache-Control: no-store\r\n"));
        assert!(headers(429).contains("Access-Control-Allow-Origin: https://yassin.app\r\n"));
    }
}
