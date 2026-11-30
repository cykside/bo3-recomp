#pragma once
// exit() is the one way out of a process that runs the C++ destructors of
// every library in it, and it runs them on the calling thread while every
// other thread carries on. The runtime itself never ends that way (it uses
// _exit, and the Android app kills its process), but code it does not own
// can: a graphics driver's shader compiler that gives up calls exit(1). On
// Android the audio client's binder thread then reads a lookup table that
// exit() has already destroyed and the process dies of SIGSEGV inside
// libaudioclient_aidl_conversion.so (C0057), a report that names the audio
// library and not whoever called exit().
//
// Arm() puts a handler in front: exit() from anywhere runs `report`, flushes
// stdio and ends the process with _Exit(status), so no destructor registered
// before the latest Arm() runs. Handlers run in the reverse order of their
// registration, which is why every call registers it again: call it after
// whatever made the statics that must not be destroyed, as often as that
// happens. The first call fixes `report` and `status`; later calls only
// register again. Destructors registered after the latest call still run,
// before the handler.
namespace exit_guard
{
    void Arm(void (*report)(), int status);
}
