"""Assemble reviewed tools by allowlist, without USB access or publication.

Updater input folders can contain private update-evidence directories. Only the
exact reviewed payload names below are read. A successful physical receipt is
required for each image; it does not imply complete UI/endurance qualification.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import zipfile

ROOT = Path(__file__).resolve().parents[1]
UPDATER = {
    'detector-clock-linux-x86_64', 'detector-clock.exe',
    'detector-update-linux-x86_64', 'detector-update.exe', 'detector-update.sh',
    'device-registry.json', 'dfu-util-linux-x86_64', 'dfu-util-windows.exe',
    'firmware.bin', 'README.txt', 'licenses/dfu-util-COPYING.txt',
    'licenses/libusb-COPYING.txt', 'licenses/upstream-binary-build.txt',
    'source/detector_clock.c', 'source/detector_serial_access.h',
    'source/detector_update.c', 'source/detector_update_config.h',
    'source/dfu-util-0.11.tar.gz', 'source/libusb-1a90627.tar.gz',
    'source/sha256.c', 'source/sha256.h',
}
CLOCK = {
    'detector-clock.exe', 'detector-clock-linux-x86_64', 'detector-clock.sh',
    'README.txt', 'source/detector_clock.c', 'source/detector_serial_access.h',
    'source/sha256.c', 'source/sha256.h',
}
MANUALS = [stem + suffix for stem in ('CoughDetector-guide', 'DustMonitor-guide')
           for suffix in ('.md', '.txt', '.pdf')]
MANUALS += ['DustMonitor-sections.md']


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def safe_name(name):
    p = PurePosixPath(name)
    if (not name or '\\' in name or ':' in name or p.is_absolute()
            or '..' in p.parts or p.as_posix() != name):
        raise ValueError('Invalid package member: ' + name)
    return name


def verified(raw, row):
    if len(raw) != row['bytes'] or digest(raw) != row['sha256']:
        raise ValueError('Input length/hash mismatch')
    return raw


def assemble(args):
    selected = json.loads((ROOT / 'bundle/selection.json').read_bytes())
    if selected['status'] != 'candidate':
        raise ValueError('This recipe stages candidates; final promotion needs its own recorded qualification')
    payload = {}

    def put(name, raw):
        safe_name(name)
        if name in payload:
            raise ValueError('Duplicate member: ' + name)
        payload[name] = raw

    def tree(prefix, folder, record, names):
        if set(record['files']) != names:
            raise ValueError('Input manifest differs from reviewed allowlist: ' + prefix)
        for name in sorted(names):
            safe_name(name)
            put(prefix + '/' + name, verified((folder / name).read_bytes(), record['files'][name]))

    clock_record = json.loads(args.clock_record.read_bytes())
    if not clock_record['passed']:
        raise ValueError('Clock package verification did not pass')
    tree('clock', args.clock, clock_record, CLOCK)
    devices = {}
    for device, folder, receipt in (
        ('C_001', args.cough, args.cough_receipt),
        ('D_001', args.dust, args.dust_receipt),
    ):
        expected = selected['devices'][device]
        manifest = json.loads((folder / 'manifest.json').read_bytes())
        actual = json.loads(receipt.read_bytes())
        for key in ('uid', 'rom_serial', 'build_id', 'image_sha256', 'product'):
            if manifest[key] != expected[key]:
                raise ValueError(device + ' selection differs: ' + key)
        for flag in ('passed', 'full_readback', 'unchanged_flash_tail',
                     'running_identity_verified', 'updater_closed', 'owner_closed'):
            if actual.get(flag) is not True:
                raise ValueError(device + ' physical receipt lacks ' + flag)
        if (actual['UID'] != expected['uid']
                or actual['selected_image'] != expected['image_sha256']
                or actual['selected_build'] != expected['build_id']
                or actual['preservation_bytes'] != 393216
                or actual['updater_exit'] != 0):
            raise ValueError(device + ' physical receipt is for another image/target')
        tree('firmware/' + device, folder, manifest, UPDATER)
        readme_key = 'firmware/' + device + '/README.txt'
        readme = payload[readme_key].decode('utf-8')
        pending = 'Prepared candidate for maintainer validation; physical update qualification is pending.'
        if readme.count(pending) != 1:
            raise ValueError('Unexpected updater README version')
        payload[readme_key] = readme.replace(pending,
            'Candidate firmware. Native Windows programming, readback and returned\n'
            'identity passed on this exact device. See the bundle manifest for\n'
            'the remaining product qualification status.').encode('utf-8')
        devices[device] = {**expected, 'image_bytes': manifest['image_bytes'],
            'physical_update_verified_on': 'Windows',
            'physical_update_receipt_sha256': digest(receipt.read_bytes()),
            'physical_update_finished_utc': actual['finished_utc'],
            'flash_address': manifest['flash_address'],
            'flash_window_bytes': manifest['flash_window_bytes']}

    converter = json.loads((ROOT / 'magnetic-csv/hourly-package-verification.json').read_bytes())
    archive = verified(args.magnetic_zip.read_bytes(), converter['archive'])
    import io
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        allowed = set(converter['files']) | {'manifest.json'}
        if len(z.namelist()) != len(allowed) or set(z.namelist()) != allowed:
            raise ValueError('Converter archive member list changed')
        for name, row in converter['files'].items():
            safe_name(name)
            put('magnetic-csv/' + name, verified(z.read(name), row))
    # All source/license names originate in the pinned, reviewed release record.
    for name in MANUALS:
        put('manuals/' + name, (ROOT / 'manual' / name).read_bytes())
    put('README.txt', (ROOT / 'bundle/README.txt').read_bytes())
    for name in ('build_bundle.py', 'selection.json'):
        put('source/bundle/' + name, (ROOT / 'bundle' / name).read_bytes())
    rows = {name: {'bytes': len(raw), 'sha256': digest(raw)}
            for name, raw in sorted(payload.items())}
    manifest = {'schema': 'cough-dust-tools-bundle/v1', 'version': selected['version'],
        'status': selected['status'], 'qualification': selected['qualification'],
        'devices': devices, 'clock_version': '0.3.0', 'magnetic_csv_version': '0.1.1',
        'files': rows}
    put('manifest.json', (json.dumps(manifest, indent=2) + '\n').encode())
    put('SHA256SUMS.txt', ''.join(digest(raw) + '  ' + name + '\n'
        for name, raw in sorted(payload.items())).encode())
    args.out.mkdir(parents=False, exist_ok=False)
    package = args.out / 'detector-tools-20261219'
    for name, raw in payload.items():
        target = package / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(raw)
    zip_path = args.out / selected['archive']
    with zipfile.ZipFile(zip_path, 'x', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, raw in sorted(payload.items()):
            info = zipfile.ZipInfo(package.name + '/' + name, (2026, 12, 19, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            executable = name.endswith(('.sh', 'linux-x86_64'))
            info.external_attr = (0o100755 if executable else 0o100644) << 16
            z.writestr(info, raw)
    with zipfile.ZipFile(zip_path) as z:
        if z.testzip() is not None:
            raise ValueError('ZIP readback failed')
        for name, raw in payload.items():
            if z.read(package.name + '/' + name) != raw:
                raise ValueError('ZIP payload readback failed: ' + name)
    archive_row = {'name': zip_path.name, 'bytes': zip_path.stat().st_size,
                   'sha256': digest(zip_path.read_bytes())}
    (args.out / (zip_path.name + '.sha256')).write_text(
        archive_row['sha256'] + '  ' + zip_path.name + '\n', encoding='ascii')
    result = {'passed': True, 'hardware_actions': 0, 'published': False,
        'payload_members': len(payload), 'archive': archive_row,
        'manifest_sha256': digest(payload['manifest.json'])}
    (args.out / 'build-receipt.json').write_text(json.dumps(result, indent=2) + '\n')
    return result


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for option in ('clock', 'clock-record', 'cough', 'cough-receipt',
                   'dust', 'dust-receipt', 'magnetic-zip', 'out'):
        p.add_argument('--' + option, type=Path, required=True)
    print(json.dumps(assemble(p.parse_args())))
