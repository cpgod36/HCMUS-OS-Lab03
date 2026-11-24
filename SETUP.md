# SETUP — Lab03 xv6 Page Table (Hệ điều hành 24_22, HCMUS)

> Tài liệu cho thành viên nhóm **và AI agent của họ**. Đọc hết trước khi làm.
> Đề bài đầy đủ: [docs/Lab3_OS_PageTable.md](docs/Lab3_OS_PageTable.md). Hướng dẫn của thầy: [docs/HuongDan_Project3_PageTable.md](docs/HuongDan_Project3_PageTable.md). Sách xv6: [docs/xv6-book/](docs/xv6-book/) (**bắt buộc đọc chương 3**, xem [docs/README.md](docs/README.md)).

## 0. Nhóm và phân công

| Thành viên | MSSV | GitHub | Nhánh git | Bài phụ trách | File được sửa |
|---|---|---|---|---|---|
| Phan Chí Cao (**nhóm trưởng**) | 24120026 | `cpgod36` | `cao` | **4.2 `vmprint`** + giải thích trang lá (`answers-pgtbl.txt` phần 2) + gộp code, `usertests`, nộp bài, report | `kernel/vm.c`, `kernel/defs.h`, `kernel/exec.c` |
| Võ Phùng Nhật Long | 24120088 | `nhlcngdz` | `long` | **4.1 USYSCALL** (tăng tốc `getpid`) + câu hỏi thêm (`answers-pgtbl.txt` phần 1) | `kernel/proc.h`, `kernel/proc.c` |
| Nguyễn Hoàng Nhật | 24120110 | `nh-996` | `nhat` | **4.3 `pgaccess`** + chương trình test riêng `pgaccesstest` | `kernel/riscv.h`, `kernel/sysproc.c`, `user/pgaccesstest.c` (mới), `Makefile` |

- Repo: https://github.com/cpgod36/HCMUS-OS-Lab03 (**private**, không được public: đề phạt 0 điểm nếu bài giống nhóm khác).
- Nhánh chính: `pgtbl` (nhánh lab pgtbl của MIT). Tag `base` = commit gốc của MIT (dùng để tạo patch nộp bài).
- Issue: #1 USYSCALL (Long), #2 vmprint (Cao), #3 pgaccess (Nhật).

**Khác LAB2:**
- Lab này dùng **`xv6-labs-2023`**, không phải 2024. Bản 2024 đã bỏ `pgaccess` (thay bằng superpages) và đổi format `vmprint`, không khớp đề của lớp.
- Phần đăng ký syscall `pgaccess` (`syscall.h`, `syscall.c`, `user.h`, `usys.pl`), `USYSCALL`/`struct usyscall` (`memlayout.h`) và `ugetpid()` (`user/ulib.c`) **đã có sẵn**, đừng thêm lại.
- Ba bài sửa **ba nhóm file khác nhau** (cột cuối bảng trên), gần như không có conflict. File chung duy nhất là `answers-pgtbl.txt` (chia sẵn 2 phần, mỗi người chỉ sửa phần của mình).

### Phụ thuộc giữa các bài

- Test `pte printout` của `make grade` so khớp cả dòng `.. .. ..509:` = **trang USYSCALL**. Vì vậy `vmprint` (Cao) chỉ pass `make grade` **sau khi bài 4.1 (Long) đã merge**. Trước đó Cao cứ test bằng mắt trong `make qemu`, output sẽ thiếu đúng dòng 509.
- Phần giải thích trang lá (Cao) phải làm trên output **sau khi** có USYSCALL.
- `pgaccess` (Nhật) độc lập hoàn toàn, làm song song.
- **Thứ tự merge:** 4.1 (Long) → 4.2 (Cao) → 4.3 (Nhật, hoặc bất cứ lúc nào xong).

---

## 1. Cài môi trường

**Đã làm ở LAB1/LAB2 thì bỏ qua**, môi trường cũ dùng được (đã kiểm tra trên máy nhóm trưởng: Ubuntu 22.04 WSL2, QEMU 9.0.2, `gcc-riscv64-linux-gnu` 11.4; bản gốc build và chạy `make grade` bình thường). Chưa có thì xem mục 1 trong `SETUP.md` của LAB2.

Nhận lời mời: mở email hoặc https://github.com/cpgod36/HCMUS-OS-Lab03/invitations → **Accept**.

Clone **trong WSL, vào thư mục home**, không clone bằng Git for Windows:

```bash
cd ~
git clone https://github.com/cpgod36/HCMUS-OS-Lab03.git
cd HCMUS-OS-Lab03
git checkout -b long        # Nhật: nhat
make qemu                   # kỳ vọng: init: starting sh, dấu nhắc $. Thoát: Ctrl+A rồi x
```

---

## 2. Quy trình làm việc với git

Giống LAB2, chỉ đổi nhánh chính thành `pgtbl`:

```bash
git checkout long                         # luôn làm trên nhánh của mình
git pull origin pgtbl                     # cập nhật trước khi bắt đầu
# ... code + test ...
git add kernel/proc.c kernel/proc.h
git commit -m "usyscall: map read-only USYSCALL page in proc_pagetable"
git push -u origin long
gh pr create --base pgtbl --title "4.1 USYSCALL" --body "..."   # khi xong bài
```

- **Không** push thẳng lên `pgtbl`, **không** `git push --force`, **không** merge PR (nhóm trưởng review và merge).
- Commit nhỏ, message rõ ràng. Lịch sử commit là bằng chứng đóng góp cá nhân.
- Không commit file build (`*.o`, `_*`, `fs.img`, `user/usys.S`, `xv6.out*`... đã có trong `.gitignore`). Kiểm tra `git status` trước khi commit.

---

## 3. Build, chạy, test

| Lệnh | Tác dụng |
|---|---|
| `make qemu` | Build và boot xv6 (thoát: `Ctrl+A`, `x`). Sau bài 4.2, lúc boot sẽ in bảng trang của `init` |
| `make clean` | Xoá file build. Chạy khi code mới không có hiệu lực hoặc build lỗi lạ sau khi pull |
| `make grade` | Chấm tự động lab pgtbl (~1–2 phút) |
| `make GRADEFLAGS=pgaccess grade` | Chỉ chạy test có tên chứa `pgaccess` (tương tự: `ugetpid`, `pte`, `usertests`) |
| `pgtbltest` (trong QEMU) | Chạy `ugetpid_test` và `pgaccess_test` |

Điểm `make grade` (tổng 46). Bản gốc chưa sửa gì được **10/46** (chỉ `usertests` pass):

| Test | Điểm | Ai lo |
|---|---|---|
| `pgtbltest: ugetpid` | 10 | Long |
| `pgtbltest: pgaccess` | 10 | Nhật |
| `pte printout` | 10 | Cao (cần bài của Long) |
| `answers-pgtbl.txt` | 5 | Long + Cao (grader chỉ kiểm tra file có ≥ 10 ký tự, nội dung chấm tay) |
| `usertests: all tests` | 10 | **Cả nhóm**: đang pass, mỗi PR phải giữ pass (`make GRADEFLAGS=usertests grade`) |
| `time` | 1 | Của MIT, không thuộc đề lớp, fail là bình thường |

**`usertests` là test hồi quy quan trọng:** nó phát hiện rò rỉ bộ nhớ (cấp trang mà không `kfree`) và kernel panic. Bài 4.1 cấp thêm 1 trang mỗi tiến trình, quên giải phóng là `usertests` fail.

---

## 4. Ghi chú kỹ thuật xv6 (đọc kỹ, đặc biệt là agent)

### 4.1. PTE và bảng trang (`kernel/riscv.h`, `kernel/vm.c`)

- Sv39: VA 39 bit = 3 × 9 bit chỉ số (L2, L1, L0) + 12 bit offset. Mỗi bảng trang là 1 trang chứa 512 PTE.
- Cờ PTE: `PTE_V` (bit 0), `PTE_R` (1), `PTE_W` (2), `PTE_X` (3), `PTE_U` (4); bit 6 là A (accessed), bit 7 là D (dirty), repo chưa định nghĩa hai bit này.
- Macro có sẵn ở cuối `riscv.h`: `PTE2PA`, `PA2PTE`, `PX(level, va)`, `PGROUNDDOWN`, `MAXVA`.
- PTE là **bảng con** nếu `PTE_V` bật và **không** có `R`/`W`/`X`; ngược lại là **lá** (xem `freewalk()`).
- `walk(pagetable, va, alloc)` trả con trỏ tới PTE cấp 0 của `va`, hoặc `0` nếu bảng trung gian chưa có (khi `alloc = 0`). **`walk` gọi `panic("walk")` nếu `va >= MAXVA`** → không được truyền địa chỉ user chưa kiểm tra vào `walk`.

### 4.2. Vòng đời trang trong tiến trình (`kernel/proc.c`) — cho bài 4.1

Làm theo đúng mẫu của `p->trapframe`:

| Chỗ | Trapframe đang làm gì | USYSCALL cần làm |
|---|---|---|
| `allocproc()` | `kalloc()` trang, thất bại thì `freeproc` + trả 0 | Tương tự; ghi `pid`. **Phải cấp trước khi gọi `proc_pagetable(p)`** vì hàm đó map trang này |
| `proc_pagetable()` | `mappages(... TRAPFRAME ...)`; lỗi thì gỡ những gì đã map rồi `uvmfree(pagetable, 0)` | Map `USYSCALL`, quyền user chỉ đọc. Lỗi thì gỡ cả `TRAMPOLINE` và `TRAPFRAME` |
| `proc_freepagetable()` | `uvmunmap(pagetable, TRAPFRAME, 1, 0)` | Gỡ map `USYSCALL` (`do_free = 0`, vì trang được giải phóng ở `freeproc`). **Quên gỡ → `uvmfree` panic `freewalk: leaf`** |
| `freeproc()` | `kfree` nếu khác 0, gán lại 0 | Tương tự |

- `kalloc()` **điền rác** (byte `5`) vào trang mới (`kernel/kalloc.c`) → phải tự khởi tạo nội dung trang.
- `exec()` tạo page table mới bằng `proc_pagetable(p)` và giải phóng cái cũ bằng `proc_freepagetable` → nếu làm đúng bảng trên, USYSCALL tự có lại sau `exec`, không cần sửa `exec.c`.

### 4.3. `vmprint` — cho bài 4.2

- Format phải khớp **từng dòng** với ví dụ trong đề (grader so bằng regex, chỉ cho phép giá trị hex khác): dòng đầu `page table %p`, mỗi PTE: dấu cách, `..` lặp lại theo độ sâu (cách nhau 1 dấu cách), rồi `<chỉ số>: pte %p pa %p`. Grader còn kiểm tra `pa == PTE2PA(pte)`.
- `%p` của kernel in `0x` + 16 chữ số hex, đúng như ví dụ. `printf` kernel không có width/padding.
- Chỉ in PTE có `PTE_V`. Chỉ đệ quy vào bảng con, không đệ quy vào lá.
- Gọi trong `exec.c` đúng như đề: `if(p->pid==1) vmprint(p->pagetable);` ngay trước `return argc;`.

### 4.4. `pgaccess` — cho bài 4.3

- Chữ ký có sẵn: user `int pgaccess(void *base, int len, void *mask);`, kernel `uint64 sys_pgaccess(void)` (`kernel/sysproc.c`; stub gốc của MIT ghi `int`, lệch với `extern uint64` trong `syscall.c`, đã sửa ở PR #4).
- `argint`/`argaddr` trả về **`void`**: phải tự kiểm tra giá trị đối số.
- Không dereference con trỏ user trong kernel: bitmask gom trong biến kernel rồi `copyout(p->pagetable, dst, (char *)&mask, nbytes)` (trả `-1` nếu địa chỉ user hỏng).
- **`pgtbltest` truyền `unsigned int abits` (4 byte) với 32 trang.** Nếu luôn `copyout` 8 byte sẽ ghi đè stack của user → chỉ chép đúng `(npages + 7) / 8` byte.
- Hardware/QEMU bật bit A khi page walk (TLB miss). Sau khi xoá bit A, TLB vẫn có thể giữ bản dịch cũ; trong xv6 việc quay về user qua trampoline có `sfence.vma` nên TLB được xoá. Nên giải thích chỗ này trong report (đề chấm "hiểu biết mã nguồn").

### 4.5. Thư viện user — KHÔNG có libc

Như LAB1/LAB2: chỉ có hàm trong `user/user.h`; `printf` không có `%c`, không width/padding; in lỗi bằng `fprintf(2, ...)`; kết thúc bằng `exit(0)`.

---

## 5. Quy ước chung của nhóm

> ⚠️ **ĐỀ XUẤT, CHƯA CHỐT.** Cứ làm theo đề xuất; muốn khác thì báo nhóm trưởng. Mọi quy ước phải ghi lại trong report.

| Bài | Vấn đề đề bài để mở | Đề xuất |
|---|---|---|
| 4.1 | Tên field trong `struct proc` | `struct usyscall *usyscall;`, đặt ngay dưới `trapframe` |
| 4.1 | Quyền PTE | `PTE_R \| PTE_U` (không `W`, không `X`) |
| 4.1 | Phần còn lại của trang | `memset` về 0 trước khi ghi `pid` (không để rác của `kalloc` lộ ra user) |
| 4.2 | Tên hàm phụ đệ quy | `static void vmprint_level(pagetable_t, int depth)` trong `vm.c`, chỉ `vmprint` có trong `defs.h` |
| 4.3 | Giới hạn số trang | Tối đa **64** trang (bitmask `uint64` trong kernel). `npages <= 0` hoặc `> 64` → `-1` |
| 4.3 | Địa chỉ | `base` làm tròn xuống trang (`PGROUNDDOWN`). Vùng `[base, base + npages*PGSIZE)` vượt `MAXVA` (kể cả tràn số) → `-1`, **kiểm tra trước khi gọi `walk`** |
| 4.3 | Trang chưa map / không phải trang user | `walk` trả 0, hoặc PTE không có `PTE_V` hay `PTE_U` → bit = 0, không coi là lỗi |
| 4.3 | `copyout` thất bại | Trả `-1` |
| 4.3 | Xoá bit A | Xoá ngay khi đọc thấy bật (như đề), kể cả khi `copyout` sau đó thất bại |
| chung | `answers-pgtbl.txt` | Viết **tiếng Việt**, chỉ sửa phần của mình (Long: phần 1, Cao: phần 2) |

**Test cho pgaccess (Nhật):** đề chấm "mức độ kiểm tra kỹ lưỡng" → viết thêm `user/pgaccesstest.c` (thêm `$U/_pgaccesstest\` vào `UPROGS` trong `Makefile`) kiểm tra: gọi 2 lần liên tiếp thì lần 2 trả mask 0 (bit A đã xoá), chỉ đọc (không ghi) cũng được tính, `npages` = 0 / âm / > 64 → `-1`, `npages` = 64, `mask` trỏ tới địa chỉ không hợp lệ → `-1`, `base` gần `MAXVA` → `-1` **và kernel không panic**, vùng có trang chưa map → bit 0. Buffer lớn trong test dùng `static` hoặc `sbrk`/`malloc` (user stack chỉ 1 trang).

**Test cho USYSCALL (Long):** ngoài `pgtbltest`, kiểm tra trong QEMU: `ugetpid()` đúng sau `fork` (con có pid riêng) và sau `exec`; ghi vào `USYSCALL` từ user phải bị kernel giết (`usertrap(): unexpected scause 0x000000000000000f`, tức store page fault) — chụp màn hình cho report. Chạy `make GRADEFLAGS=usertests grade` để chắc không rò rỉ trang.

---

## 6. Khi hoàn thành bài — gửi cho nhóm trưởng

1. PR vào `pgtbl` từ nhánh của mình. Build không warning (`-Werror`), test của bài mình pass, **`usertests` vẫn pass**.
2. Một đoạn ngắn (markdown, trong mô tả PR) cho report:
   - Ý tưởng giải pháp (không dán code, đề cấm đưa code vào report).
   - Các case đã test và kết quả, kèm **ảnh chụp màn hình** QEMU.
   - Khó khăn gặp phải, quy ước đã chọn.
3. **Hiểu code của mình.** Đề chấm cả "sự hiểu biết về mã nguồn", có thể bị hỏi trực tiếp.

---

## 7. Dành riêng cho AI agent

- Phạm vi: chỉ làm bài của người đang dùng bạn (mục 0), chỉ sửa các file ở cột "File được sửa" của người đó (và phần của họ trong `answers-pgtbl.txt`). Không sửa `SETUP.md`/`docs/` (báo nhóm trưởng nếu thấy sai).
- Không thêm lại những thứ đã có sẵn (mục 0, "Khác LAB2").
- Sau mỗi thay đổi: `make qemu` phải build sạch; chạy `pgtbltest` và `make GRADEFLAGS=<test của bài> grade`; trước khi tạo PR chạy thêm `make GRADEFLAGS=usertests grade`.
- Git: chỉ commit/push lên nhánh của người dùng. Không push `pgtbl`, không force push, không merge, không đổi cài đặt repo.
- Không chép lời giải có sẵn trên mạng (đề phạt 0 điểm nếu bài giống nhau). Viết code dễ đọc, comment ngắn ở chỗ khó, để thành viên giải thích được khi bị hỏi.
- Không làm `time.txt` của MIT.

## 8. Nộp bài (nhóm trưởng làm)

**Làm trong WSL**, trên cây đã commit hết (`git status` sạch):

```bash
git checkout pgtbl && git pull
make clean
mkdir -p ../submit
# patch: ghi ra NGOÀI repo; `git diff` trần sẽ rỗng vì mọi thứ đã commit
git diff base HEAD -- . ':(exclude)docs' ':(exclude)SETUP.md' > ../submit/24120026_24120088_24120110.patch
# source zip: dùng git archive (đúng trạng thái make clean, không lẫn xv6.out,
# __pycache__, .git, docs/, SETUP.md) và GIỮ quyền thực thi của grade-lab-pgtbl
git archive --format=zip --prefix=xv6-labs-2023/ -o ../submit/xv6-labs-2023.zip HEAD -- . ':(exclude)docs' ':(exclude)SETUP.md'
# zip nộp: 24120026_24120088_24120110.zip gồm _Report.pdf + .patch + xv6-labs-2023.zip
```

**Không** nén thư mục bằng Explorer/`Compress-Archive` của Windows: zip sẽ mất bit thực thi của `grade-lab-pgtbl` và `make grade` trên máy chấm báo `Permission denied`.
