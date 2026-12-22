## Ideas for articles

- [ ] bavarian: notes
- [ ] sql at scale is not fun
- [ ] Less is more: `dig` under DTrace
- [ ] Go data race avoidance guidelines
- [ ] Parse protobuf by hand
- [ ] CRDB Optimization part 6: the slow partial index
- [ ] DTrace + CGO lack of `:return` probe fire:
```d
pid$target::*cryptoSource*Uint64*:entry {self->t=1}

pid$target::*cryptoSource*Uint64*:return {self->t=0}

pid$target::*rand*: /self->t/ {}
```
- [ ] The many ways I have sped up our Go codebase
    - Use bcrypt's fastest parameter
    - Re-use a precomputed (at startup) bcrypt hash in tests
    - Skip a JOIN by loading 'constant' values from the database and doing a map lookup
    - Remove one case for PBKDF2 where the number of iteration was too high
    and that resulted in 15s of run time just for this case.
    - Remove some test parallelization
    - Remove fault injection that leads to unrecoverable errors
    - Remove flaky test for unused function
    - Directory walk: replace `if isDir() { continue}` with `if !isFile() {continue}` to skip non regular files. 
    - Bonus: Replace double locking of std map by a sync.Map
- [ ] Clever and surprising stuff I found in the Go implementation
    - `Transition from growing 2x for small slices to growing 1.25x for large slices. This formula gives a smooth-ish transition between the two.` (runtime/slice.go)
    - Channel elements are limited in size to 1<<16 (runtime.chan.go)
- [ ] A tale of two APIs: Device Attestation on iOS and Android
- [ ] a weird advantage of using TLA+ (using TLA+ generated traces as input for the real program)
- [ ] compiler architecture and implementation with live playground
- [ ] For a few data races more
    + `ctx` accidental reassignement
    + mutating cache entry
    + using `*testing.T` from multiple goroutines.
    + adding synchronization does not fix it: e.g. `pop.SetNowFunc()`
    + custom concurrent map implementation vs sync.Map
    + using random number generator concurrently
    + have to document invariants in comments instead of in the type system
- [ ] A physical simulation of the transverse flute
- [ ] How DWARF works/Solving an AOC problem with DWARF (VM)
- [ ] How register allocation works (with visualization)
- [ ] sql differences between databases - porting an application to MySQL/PostgreSQL/SQLite
- [ ] HTTP server using arenas
- [ ] Banjo chords
- [ ] Dtrace VM
- [ ] From BIOS to bootloader to kernel to userspace
- [ ] SHA1 multi-block hash
- [ ] How CGO calls are implemented in assembly
- [ ] Weird and surprising things about x64 assembly
  + non symmetric mnemonics (`cmp 1, rax` vs `cmp rax, 1`)
  + some different mnemonics encode to the same bytes (`jne`, `jz`)
  + different calling convention for functions & system calls in the SysV ABI (4th argument)
  + no (to my knowledge) mnemonic accepts 2 immediates or effective addresses as operands  e.g. `cmp 1, 0`
  + some less than optimal encodings are forced to avoid accidentally using RIP relative addressing, e.g. `lea rax, [r13]` gets encoded as `lea rax, [r13 + 0]`
  + Some operands size are small and force using a move-to-register e.g. `add rax, 1<<32` is illegal, need `mov rbx, 1<<32; add rax, rbx`
- [ ] Implement DTrace from scratch, from first principles
      + mmap `/dev/dtrace`
      + Load `.d` files with definitions
      + Use `ioctl` on `/dev/dtrace`'s fd with commands (`DTRACEIOC_GO`, `DTRACEIOC_STOP`) and optionally data (e.g. DOF)
      + DOF is a bit like ELF: contains metadata about the machine etc, several sections, including one for the DIF (bytecode for the in-kernel DTrace VM). It's a lot like a Java .class file. Interestingly DOF supports sections for comments and source code?
      + Probes are enabled with `ioctl` commands
      + `ioctl` is both a command and also gets its (optional) 3rd argument filled by the kernel.

## Blog implementation

- [x] gen: check that for foo.md in Git, foo.html is also in git 
- [ ] gen: check that for an image mentioned in markdown, the file is also in git
- [ ] browser: search with `/` shortcut and appears on the side
- [ ] browser: search shows the full title path to the match e.g. 'my_article: foo/bar/baz'
- [ ] gen: Articles excerpt on the home page?
- [ ] gen: Link to related articles at the end (requires post-processing after all articles have been generated)
