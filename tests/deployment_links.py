# Copyright (C) 2026 RF StateSide LLC; SPDX-License-Identifier: AGPL-3.0-or-later
"""Create real directory redirects in disposable deployment test trees."""
import sys


def junction(link, target):
    import _winapi
    _winapi.CreateJunction(str(target), str(link))
    assert link.resolve(strict=True) == target.resolve(strict=True)


def directory_link(link, target):
    try:
        link.symlink_to(target, target_is_directory=True)
    except OSError as error:
        if sys.platform != 'win32' or error.winerror != 1314:
            raise
        # Standard Windows accounts can create junctions without symlink rights.
        junction(link, target)
