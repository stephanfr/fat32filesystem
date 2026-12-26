# fat32filesystem

`fat32filesystem` contains the FAT32 filesystem implementation and supporting parsing/path/cache code extracted from RPIBareMetalOS.

Current scope:

- FAT32 core implementation (`fat32_*`)
- Filesystem support modules used by FAT32 (`filesystem_errors`, `filesystem_path`, `partition`, `master_boot_record`, `file_map`)

OS integration (`filesystems.cpp`, entity registry wiring, device bootstrap) remains in RPIBareMetalOS.

## Locking

Whatever links the library supplies two functions (`include/filesystem/filesystem_lock.h`):

- `GetCurrentTaskOwnerId()` returns an id unique to the calling task, never 0.
- `filesystems::MakeTaskMutex()` returns a lock that puts a waiting task to sleep. Each mounted volume has one, held through
  the device's reads and writes. It need not be recursive.

A build in which a single task uses the filesystem can set `FILESYSTEM_LOCKING` to 0, and then needs neither.
