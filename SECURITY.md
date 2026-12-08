# Security

This library drives the bus of a TRS-80 Model I from an Arduino and reads and writes an SD card. A defect here can do more than stop a sketch.

## What Counts

Report it as described below, and not in a public issue, when the library used as documented can

- damage a Model I or the shield, for example by driving a line the other side drives as well
- drive the bus when the sketch did not ask for it
- let a `FileBrowser` that is restricted to a folder list or open something outside that folder
- corrupt memory on the Arduino: a read or write past a buffer, a format string taken from data, an object used after it was freed
- corrupt the file system of an SD card, or remove or overwrite a file that the sketch did not name

A sketch that asks for something dangerous and gets it is not a defect in this sense: `Model1LowLevel` hands out the signals on purpose. A crash, a wrong drawing or a wrong value is a bug, and the bug report template is the place for it.

## Reporting

- Write to info@retrostack.org, the address of the maintainer in `library.properties`, with "Security" in the subject.
- If the Security tab of the repository offers "Report a vulnerability", you can use that instead. It is GitHub's private vulnerability reporting, if it is enabled, and the report stays between you and the maintainers.

Do not put the details in a public issue.

Say which version you looked at, which hardware is involved and how to reproduce it. The fields of the bug report template are a good guide.

## After a Report

The maintainer answers within 14 days, as a best effort. A defect that is confirmed to damage a Model I or the shield is warned of in `README.md` and in `docs/Troubleshooting.md` as soon as it is confirmed, before the fix is released, so that nobody else runs into it in the meantime. The warning says what to avoid.

## Supported Versions

A release is a tag of the repository, as [RELEASING.md](RELEASING.md) makes it. Supported are `main` and the newest tag: a fix goes into `main` and into the next release. Earlier tags are not patched; the fix is to update. The newest tag is `1.3.2` today, from before 2.0.0, so until a 2.x version is tagged the supported line is `main`. [CHANGELOG.md](CHANGELOG.md) lists what each release fixed.
