# Hướng dẫn Project 3 — Page Table

> Chuyển từ `Hướng dẫn project 3 - PageTable.pdf` (ThS. Lê Viết Long), giữ nguyên nội dung.

## 1. Tăng tốc system call

Hướng dẫn tăng tốc system call `getpid()` bằng vùng nhớ chia sẻ.

**B1. Thêm địa chỉ `USYSCALL` trong `kernel/memlayout.h`**
- Khai báo một hằng địa chỉ tên là `USYSCALL`.
- Đặt `USYSCALL` nằm thấp hơn `TRAPFRAME` đúng 1 trang (`1 * PGSIZE`).

**B2. Định nghĩa cấu trúc dùng để chia sẻ (`struct usyscall`)**
- Tạo file header mới (ví dụ `kernel/usyscall.h`).
- Định nghĩa một cấu trúc chứa ít nhất một trường là `pid` (lưu PID của tiến trình hiện tại).

**B3. Bổ sung con trỏ trong `struct proc` (file `kernel/proc.h`)**
- Thêm một con trỏ kiểu `struct usyscall *` vào `struct proc`.
- Con trỏ này trỏ tới trang bộ nhớ dùng để chia sẻ giữa kernel và user.

**B4. Cấp phát và khởi tạo trang chia sẻ trong `allocproc()` (file `kernel/proc.c`)**
- Trong hàm cấp phát tiến trình mới, sau khi đã có PID và trapframe:
  - Cấp phát một trang cho usyscall bằng `kalloc`.
  - Ghi giá trị PID của tiến trình vào trường `pid` trong cấu trúc chia sẻ.
  - Xóa/khởi tạo sạch phần còn lại của trang nếu cần.

**B5. Map trang chia sẻ vào không gian địa chỉ user trong `proc_pagetable()`**
- Trong hàm tạo page table cho process, sau khi map `TRAPFRAME` và `TRAMPOLINE`:
  - Map địa chỉ ảo `USYSCALL` tới trang vật lý chứa `struct usyscall` của tiến trình.
  - Thiết lập quyền truy cập sao cho user chỉ được đọc (user read-only).

**B6. Giải phóng và gỡ map khi hủy tiến trình**
- Trong hàm giải phóng tiến trình (`freeproc`):
  - Giải phóng trang bộ nhớ được cấp cho usyscall nếu tồn tại.
- Trong hàm giải phóng page table (`proc_freepagetable`):
  - Bỏ map vùng `USYSCALL` khỏi page table (giống cách xử lý cho `TRAPFRAME` và `TRAMPOLINE`).

**B7. Viết hàm "nhanh" phía user (ví dụ `ugetpid`)**
- Khai báo lại cùng cấu trúc chia sẻ phía user (file header bên user).
- Viết một hàm ở user space:
  - Lấy địa chỉ `USYSCALL` (đã được map).
  - Ép kiểu sang con trỏ cấu trúc chia sẻ.
  - Đọc trực tiếp trường `pid` và trả về.
- Khai báo prototype hàm này trong header dùng cho chương trình user.

**B8. Viết chương trình user để kiểm tra**
- Tạo một chương trình gọi cả `getpid()` (system call bình thường) và hàm "nhanh" đọc từ `USYSCALL`.
- In ra hai giá trị PID và kiểm tra chúng trùng nhau.
- Chạy thử trong xv6 để xác nhận thiết lập vùng chia sẻ thành công.

> [!NOTE]
> Đã kiểm tra repo `xv6-labs-2023` (nhánh `pgtbl`): `USYSCALL` + `struct usyscall` có sẵn trong `kernel/memlayout.h`, `ugetpid()` có sẵn trong `user/ulib.c`, test có sẵn trong `user/pgtbltest.c` → **bỏ qua B1, B2, B7, B8**. Chỉ cần làm B3–B6.

## 2. In bảng trang

Hướng dẫn: In bảng trang với `vmprint()`.

**B1. Đọc `freewalk()` trong `kernel/vm.c`**
- Hiểu cách nó duyệt 512 PTE.
- Hiểu cách nó phân biệt: PTE là bảng con hay là trang dữ liệu (leaf).

**B2. Viết hàm `vmprint()` trong `kernel/vm.c`**
- In dòng đầu: địa chỉ bảng trang được truyền vào.
- Gọi một hàm đệ quy phụ để:
  - Duyệt 512 PTE.
  - Bỏ qua PTE không hợp lệ.
  - In: độ sâu (bằng số nhóm `..`), chỉ số PTE, giá trị PTE, địa chỉ vật lý.
  - Nếu PTE là bảng con → đệ quy xuống cấp dưới, tăng độ sâu.
  - Nếu PTE là leaf → chỉ in, không đệ quy tiếp.

**B3. Khai báo `vmprint()` trong `kernel/defs.h`**
- Thêm prototype của `vmprint()` trong nhóm hàm của `vm.c`.

**B4. Gọi `vmprint()` trong `kernel/exec.c`**
- Trong hàm `exec()`, sau khi gán `p->pagetable` mới, trước `return argc;`:
  - Nếu `p->pid == 1` thì gọi `vmprint(p->pagetable)`.

**B5. Chạy và kiểm tra**
- `make qemu` → xem lúc boot, bảng trang của `init` được in ra đúng format (có `..`, chỉ số PTE, `pte`, `pa`).
- `make grade` → kiểm tra pass bài test in bảng trang.

## 3. Phát hiện trang đang truy cập

### Cài đặt `pgaccess`

**B1. Hiểu PTE và bit "accessed" (`PTE_A`)**
- Mở file định nghĩa PTE (thường là `riscv.h`).
- Xem các bit: valid, read, write, execute, user,…
- Hiểu rằng phần cứng RISC-V sẽ tự động bật bit "accessed" trong PTE khi trang đó được dùng (TLB miss).

→ Ý nghĩa: ta có thể "hỏi" PTE: trang này đã được đụng tới chưa?

**B2. Hiểu cấu trúc page table và hàm `walk()`**
- Mở `vm.c`, đọc hàm `walk()`:
  - Input: địa chỉ ảo (virtual address), page table gốc.
  - Output: con trỏ tới PTE tương ứng.
- Hiểu rằng: muốn biết trạng thái 1 trang → phải tìm đúng PTE của nó bằng `walk()`.

**B3. Thêm cờ bit "accessed" (`PTE_A`)**
- Trong file định nghĩa PTE, định nghĩa thêm cờ biểu diễn "trang đã được truy cập" (giá trị 64, bit thứ 6).

**B4. Khai báo system call `pgaccess`**
- Thêm mã số `SYS_pgaccess` trong `syscall.h`.
- Thêm entry trong bảng syscall (`syscall.c`): `SYS_pgaccess` → `sys_pgaccess`.
- Khai báo prototype `sys_pgaccess()` trong `defs.h`.

**B5. Cài đặt `sys_pgaccess()` trong `sysproc.c`**
- Dùng `argaddr` / `argint` để lấy 3 tham số từ user:
  1. Địa chỉ ảo bắt đầu.
  2. Số trang cần kiểm tra.
  3. Địa chỉ buffer bên user để nhận bitmask.
- Khởi tạo biến `mask = 0`.
- Với từng trang `i` từ `0` đến `npages-1`:
  - Tính địa chỉ ảo của trang thứ `i`.
  - Dùng `walk()` để lấy PTE tương ứng từ `p->pagetable`.
  - Nếu PTE có bật bit "accessed":
    - Bật bit thứ `i` trong `mask`.
    - Xóa bit "accessed" trong PTE (để lần sau đo lại).
- Dùng `copyout()` chép `mask` về buffer của user.
- Trả về `0` nếu thành công, hoặc giá trị lỗi nếu có vấn đề.

**B6. Kết nối syscall phía user**
- Thêm prototype `pgaccess()` trong `user.h`.
- Thêm entry `pgaccess` trong file syscall phía user (vd. `usys.S`), tương tự các syscall khác.

**B7. Kiểm tra hoạt động**
- Biên dịch, chạy xv6.
- Chạy chương trình `pgtbltest` (đã cho sẵn trong lab).
- Sau đó chạy `make grade` để kiểm tra bài test `pgaccess` đã pass chưa.

> [!NOTE]
> Đã kiểm tra repo `xv6-labs-2023`: B4 và B6 **có sẵn** (`SYS_pgaccess` = 30 trong `syscall.h`, `extern` + entry trong `syscall.c`, prototype trong `user/user.h`, `entry("pgaccess")` trong `usys.pl`). `sys_pgaccess()` đã có stub trong `kernel/sysproc.c` (trả về `int`, chỉ `return 0`). Việc còn lại: B3 (`PTE_A`) và B5 (viết thân hàm).
