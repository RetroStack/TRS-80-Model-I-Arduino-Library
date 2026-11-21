# Security

This library drives the bus of a TRS-80 Model I from an Arduino and reads and writes an SD card. A defect here can do more than stop a sketch.

## What Counts

Report it as described below, and not in a public issue, when the library used as documented can

- damage a Model 1 or the shield, for example by driving a line the other side drives as well
- drive the bus when the sketch did not ask for it
- let a `FileBrowser` that is restricted to a folder list or open something outside that folder
- corrupt memory on the Arduino: a read or write past a buffer, a format string taken from data, an object used after it was freed

A sketch that asks for something dangerous and gets it is not a defect in this sense: `Model1LowLevel` hands out the signals on purpose. A crash, a wrong drawing or a wrong value is a bug, and the bug report template is the place for it.

## Reporting

- If the Security tab of the repository offers "Report a vulnerability", use it. That is GitHub's private vulnerability reporting, and the report stays between you and the maintainers.
- If it does not, open an issue that says you have a security report and asks for a private channel. Put no details in the issue.

Say which version you looked at, which hardware is involved and how to reproduce it. The fields of the bug report template are a good guide.

## Supported Versions

Fixes go into the latest release. Earlier releases are not patched: the fix is to update. [CHANGELOG.md](CHANGELOG.md) lists what each release fixed.
