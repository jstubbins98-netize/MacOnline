"""Write a single-application, nonbootable 400K Macintosh File System disk."""
from pathlib import Path
from struct import pack_into, unpack_from
import sys

SECTOR = 512
BLOCK = 1024
SIZE = 800 * SECTOR
DIRECTORY = 4
FIRST_DATA = 16
BACKUP = SIZE - 2 * SECTOR
COUNT = (BACKUP - FIRST_DATA * SECTOR) // BLOCK


def make_image(macbin):
    if len(macbin) < 128 or macbin[65:73] != b'APPLMOnl':
        raise ValueError('Expected a MacOnline! MacBinary application')
    data_len, res_len, created, modified = unpack_from('>4I', macbin, 83)
    res_start = 128 + ((data_len + 127) // 128) * 128
    if not res_len or res_start + res_len > len(macbin):
        raise ValueError('Missing or truncated application resource fork')

    disk = bytearray(SIZE)
    entry = DIRECTORY * SECTOR
    # In-use entry, Finder type, creator, hasBundle, uninitialized position,
    # root folder, file number. Finder assigns a position on first open.
    pack_into('>BB8sHhhHI', disk, entry, 0x80, 0, macbin[65:73],
              0x2000, -1, -1, 0, 1)
    pack_into('>II11p', disk, entry + 42, created, modified, b'MacOnline!')

    # Files start at allocation block 2. Each 12-bit link names the next
    # block; 1 ends a fork and 0 means the block is free.
    links = []
    for offset, fork in ((22, macbin[128:128 + data_len]),
                         (32, macbin[res_start:res_start + res_len])):
        if not fork:
            continue
        blocks = (len(fork) + BLOCK - 1) // BLOCK
        if len(links) + blocks > COUNT:
            raise ValueError('MacOnline! no longer fits on a 400K MFS disk')
        first = 2 + len(links)
        pos = FIRST_DATA * SECTOR + len(links) * BLOCK
        disk[pos:pos + len(fork)] = fork
        pack_into('>HII', disk, entry + offset, first, len(fork), blocks * BLOCK)
        links.extend(range(first + 1, first + blocks))
        links.append(1)

    # Master directory block (sectors 2-3), followed by a 12-sector directory.
    mdb = 2 * SECTOR
    pack_into('>HII5HIIHIH28p', disk, mdb, 0xD2D7, created, 0, 0, 1,
              DIRECTORY, FIRST_DATA - DIRECTORY, COUNT, BLOCK, BLOCK,
              FIRST_DATA, 2, COUNT - len(links), b'MacOnline')
    if len(links) % 2:
        links.append(0)
    pos = mdb + 64
    for high, low in zip(links[::2], links[1::2]):
        disk[pos:pos + 3] = ((high << 12) | low).to_bytes(3, 'big')
        pos += 3
    disk[BACKUP:] = disk[mdb:DIRECTORY * SECTOR]
    return disk


if __name__ == '__main__':
    source, output = map(Path, sys.argv[1:])
    output.write_bytes(make_image(source.read_bytes()))
