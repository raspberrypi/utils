# Example artefacts

These are example artefacts, ready to build and deploy. They are scripts which
should work on any device running Raspberry Pi OS with Remote Update enabled
(see the [otamaker README](../README.md#enabling-remote-update)).

Each artefact is identified by its _mhash_: the SHA256 of its manifest, which
covers the contents file and every payload. Because the mhash depends only on
those files, and not on when or where the artefact was built, anyone who builds
one of these artefacts from the files here gets the mhash listed below. If you
are given an artefact with one of these mhashes, you therefore know exactly
what it will run on your devices.

**Contents**

- [Checking the mhashes](#checking-the-mhashes)
- [blinky](#blinky)
- [aptupgrade](#aptupgrade)
- [sysinfo](#sysinfo)
- [Revisions](#revisions)

## Checking the mhashes

Build the artefacts from this directory with:

```
$ cmake .
$ make
[ 33%] Building artefact aptupgrade
Contents:
  _manifest_.yaml
  aptupgradescript

Artefact: .../artefacts/aptupgrade.tar.zst
SHA256:   7c688a6b5ace03b03c41dfd178db323e772bbf047404a3f4a164e7c407faafe7 (manifest)
...
```

Each artefact is built as a manifest artefact (`otamaker -m`), using the
otamaker in the parent directory, and its mhash is the SHA256 labelled
`(manifest)`. Nothing is installed. `make` only rebuilds an artefact when its
files change, so it only prints the mhashes of the artefacts it rebuilds, but
each mhash is also written to `<name>.tar.zst.manifest.sha256sum`:

```
$ grep . *.manifest.sha256sum
aptupgrade.tar.zst.manifest.sha256sum:7c688a6b5ace03b03c41dfd178db323e772bbf047404a3f4a164e7c407faafe7
blinky.tar.zst.manifest.sha256sum:f046892274f035830f88b705d15ab26d72d7130eb7878ee10fa8d2755edd8bbe
sysinfo.tar.zst.manifest.sha256sum:5a3a445e22b2057c5ad33eef2ecb61c7ca93b6f283de2e7de93092f52deaddd0
```

You can equally run otamaker yourself:

```
$ otamaker -m sysinfo.yaml
```

The mhash depends on every byte of the payloads, and of the contents file
apart from its comments, so check them out unmodified. `.gitattributes` keeps
Unix line endings on Windows.

## blinky

Flashes the device's activity LED eight times, then returns it to its previous
state. Useful for finding out which of several devices is which. See
[Example 1: Blinky](../README.md#example-1-blinky) for how it works.

| Version | mhash                                                              |
|---------|--------------------------------------------------------------------|
| 1.0     | `f046892274f035830f88b705d15ab26d72d7130eb7878ee10fa8d2755edd8bbe` |

## aptupgrade

Runs `apt update` and `apt full-upgrade`, upgrading the installed packages to
the latest versions available from the device's configured repositories. If the
upgrade leaves a reboot pending (`/var/run/reboot-required`), the device
reboots to finish it.

`full-upgrade` removes installed packages where that is needed to upgrade
others, such as when a library is replaced by a new version with a different
package name, and may also remove old kernels. Any packages which were removed
or held back are reported, along with the totals. If the upgrade fails, the
output of `apt full-upgrade` is reported instead.

Any errors from `apt update` are reported, but don't stop the upgrade, so that
one unreachable repository doesn't prevent upgrades from the others.

When a package's configuration file has been changed locally and the package
has a new version of it, the local version is kept, and the new version is
installed beside it as `<file>.dpkg-dist` (`--force-confdef --force-confold`).
Configuration files which haven't been changed locally are updated as normal.

| Version | mhash                                                              |
|---------|--------------------------------------------------------------------|
| 1.0     | `97b21166f85e3f3584e6214423f4deeb570dbe10de4ff6dd32c3e5ffd9d379c1` |
| 1.1     | `7c688a6b5ace03b03c41dfd178db323e772bbf047404a3f4a164e7c407faafe7` |

Version 1.0 used `apt upgrade`, which never removes a package and so holds back
any upgrade which needs to, without reporting it.

## sysinfo

Reports the installed versions of `rpi-connect` (or `rpi-connect-lite`) and
`rpi-connect-ota`, followed by the output of `raspinfo`, which describes the
device's hardware, firmware, configuration and recent kernel messages. Nothing
on the device is changed.

`raspinfo` masks IP and MAC addresses, but its output includes
`config.txt`, the kernel command line and the kernel log, so look through it
before passing it on.

| Version | mhash                                                              |
|---------|--------------------------------------------------------------------|
| 1.0     | `5a3a445e22b2057c5ad33eef2ecb61c7ca93b6f283de2e7de93092f52deaddd0` |

## Revisions

Earlier versions of an artefact may still be in use, so a revision doesn't
replace them: each version keeps its own mhash. To revise an artefact:

1. Change its script, and raise the `version` in its contents file, so that
   the revision is distinguishable in the device's logs as well as by its
   mhash.
2. Run `make` and add a row for the new version to the artefact's table,
   newest last, leaving the earlier rows in place. Note what changed below the
   table if it isn't obvious.
3. Commit the change, so that each mhash in the tables can be reproduced from
   the commit that added it.

A new artefact also needs an `add_artefact` line in `CMakeLists.txt`, naming
its payload files.

To reproduce the mhash of an earlier version, check out the commit which added
it and run `make` there. A later otamaker may build a different manifest from
the same files, which is why the build uses the otamaker from the same
checkout.
