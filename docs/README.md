# Tài liệu Lab03 (bản markdown)

| File | Nguồn | Nội dung |
|---|---|---|
| [Lab3_OS_PageTable.md](Lab3_OS_PageTable.md) | `Lab3_OS_PageTable.pdf` | **Đề bài**: quy định nộp, 3 phần: tăng tốc `getpid` (USYSCALL), `vmprint()`, syscall `pgaccess()` |
| [HuongDan_Project3_PageTable.md](HuongDan_Project3_PageTable.md) | `Hướng dẫn project 3 - PageTable.pdf` | Hướng dẫn từng bước của thầy cho cả 3 phần |

## Chương sách liên quan tới Lab03

Sách xv6 tách theo chương: [xv6-book/](xv6-book/)

- [ch03-page-tables.md](xv6-book/ch03-page-tables.md): **bắt buộc đọc** — Sv39, PTE flags, `walk`, `mappages`, `freewalk`, Hình 3.4 (user address space, dùng cho câu giải thích trang lá của `vmprint`).
- [ch04-traps-and-system-calls.md](xv6-book/ch04-traps-and-system-calls.md): trampoline/trapframe, `argaddr`/`argint`, `copyout` — cần cho `pgaccess`.
- [ch02-operating-system-organization.md](xv6-book/ch02-operating-system-organization.md): `struct proc`, `allocproc` (đọc thêm nếu cần).
