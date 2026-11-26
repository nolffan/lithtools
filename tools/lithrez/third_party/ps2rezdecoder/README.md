file-list.txt and LICENSE (MIT) from StenApp's ps2rezdecoder,
https://github.com/StenApp/ps2rezdecoder, `ps2rezdecoder/file list.txt` at
commit caf820b (2026-11-25), unchanged. It names the files of the PS2
NOLF's LITH_PS2.REZ, one path per line.

lithtools compiles it in after its own list (core/data/ps2-names.txt,
which tests/ps2_names.py recovers): a name for a hash the own list names
already is not used, so the own list's spelling stays. On each disc this
list names 114 more files: then all but 10 of the US disc's non-empty
files and 11 of the European disc's have a name (docs/PS2REZ.md). To
update it, replace file-list.txt with a later copy and change the commit
above.
