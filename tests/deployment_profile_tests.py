# Copyright (C) 2026 RF StateSide LLC; SPDX-License-Identifier: AGPL-3.0-or-later
"""Production profile persistence, unsafe-path rejection and credential backend exclusion."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from deployment_links import directory_link, junction

probe = sys.argv[1]
with tempfile.TemporaryDirectory(prefix='raynmea-deployment-profile-') as temporary:
    root = Path(temporary).resolve()
    def run(arguments, success=True):
        result = subprocess.run([probe, *map(str, arguments)], capture_output=True, text=True, timeout=10)
        assert (result.returncode == 0) == success, result.stderr
        return json.loads(result.stdout) if success else None
    a, b = root / 'one', root / 'two'
    one = run(['--no-nmea', '--isolated-profile', a, '--write'])
    assert Path(one.pop('file')) == a / 'settings/RFStateSide/RayNmeaSimulator.ini'
    assert one == {'ini': True, 'fallbacks': False, 'value': 'private', 'credentialsBlocked': True}
    assert run(['--no-nmea', '--isolated-profile', a])['value'] == 'private'
    assert run(['--no-nmea', '--isolated-profile', b])['value'] == 'missing'
    missing = root / 'no-standalone'
    for args in [['--isolated-profile', missing], ['--no-nmea', '--isolated-profile'],
                 ['--no-nmea', '--isolated-profile', 'relative'], ['--no-nmea', '--isolated-profile', Path.home()]]:
        run(args, success=False)
    assert not missing.exists()
    target = root / 'outside'
    target.mkdir()
    directory_link(root / 'link', target)
    run(['--no-nmea', '--isolated-profile', root / 'link', '--write'], success=False)
    run(['--no-nmea', '--isolated-profile', root / 'link/nested', '--write'], success=False)
    assert not list(target.iterdir())
    outside = target / 'RayNmeaSimulator.ini'
    outside.write_text('preserve this fixture')
    if sys.platform == 'win32':
        # Exercise both settings ancestors even on hosts that permit symlinks.
        for index, part in enumerate(('settings', 'settings/RFStateSide')):
            profile = root / f'junction-{index}'
            link = profile / part
            link.parent.mkdir(parents=True)
            junction(link, target)
            run(['--no-nmea', '--isolated-profile', profile, '--write'], success=False)
            assert list(target.iterdir()) == [outside]
            assert outside.read_text() == 'preserve this fixture'
    redirected = root / 'redirected/settings/RFStateSide/RayNmeaSimulator.ini'
    redirected.parent.mkdir(parents=True)
    try:
        redirected.symlink_to(outside)
    except OSError as error:
        if sys.platform != 'win32' or error.winerror != 1314:
            raise
        print('File symlink unavailable (WinError 1314). Checking a junction at the INI path.')
        junction(redirected, target)
    run(['--no-nmea', '--isolated-profile', root / 'redirected', '--write'], success=False)
    assert outside.read_text() == 'preserve this fixture'
print('PASS persistence, cross-profile isolation, disabled fallback, fail-closed paths and credential exclusion')
