# 0002. The Lid on macOS

- Status: Accepted
- Date: 2027-01-01

## Context

The public way to keep a Mac awake, an assertion, does not count once the lid closes without another display. Two ways are left:

- `pmset disablesleep 1`, which needs an administrator, stays after a restart, and also blocks the Sleep command.
- A call to the power management of the kernel that only turns off sleep for the lid. It needs no password. Apple does not document it, but has it in the source of macOS, and other apps use it.

Neither ends with the app that asked for it, so a crash would leave a Mac that never sleeps in a bag.

## Decision

Use the call to the kernel, together with assertions for the time when the lid is open.

A second process of the same program, the guard, waits for the end of the app and then lets go of the lid. It notices a crash and `kill -9` too, because the system closes the pipe between them.

The lid is held again every 30 seconds, because macOS can take it back, such as when the charger comes or goes.

The screen is locked with a private function, because there is no public one that locks at once. Without that function, the screen still turns off.

## Consequences

- No password and no permission.
- Apple may remove either call in any version. The switch then says that the system refused, and `pmset` with a password is the way back.
- Another app that uses the same call, such as Amphetamine, shares one setting with Hemowake. When either lets go, both lose the lid. Hemowake takes it back within 30 seconds.
- When both processes are killed at once, the lid stays held until the next start and quit of Hemowake, or a restart.
