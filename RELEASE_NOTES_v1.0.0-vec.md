# Release Notes — `v1.0.0-vec` (`aminabadpool-maker/cjang`)

انتشار `v1.0.0-vec` روی شاخهٔ `main` (کامیت `4e1b00e55d880e6a69ec2af28b17e1e133c3ad3f`، تگ حاشیه‌نویسی‌شده `65f6a6e`) جستجوی برداری یادداشت‌ها را به‌صورت یکپارچه، آزمایش‌شده و قابل‌گیت در خط بیلد C11 مخزن تثبیت می‌کند.

## تغییرات کلیدی
* **موتور و هوک برداری:** افزودن `cj_note_vec_v1` برای ایندکس‌گذاری و جستجوی کسینوسی و `cj_note_vec_hook_v1` برای همگام‌سازی چرخهٔ عمر و پایداری با `pthread`.
* **مسیر HTTP و گیتینگ:** اتصال `POST /notes/search` در `cj_portal_router_v36.c` به `cj_note_http_search_resp` تحت پرچم `CJANG_OPT_VEC` (بازگشت `501` با `vec_disabled` در حالت غیرفعال و `405` برای متدهای نامعتبر).
* **تست دودی و یکپارچه‌سازی Makefile:** افزودن `scripts/smoke_notes_search.sh` برای بررسی هر دو حالت `VEC=OFF` و `VEC=ON` و اتصال آن به هدف `test-vec` در کنار `test-vec-san` (`ASan` + `UBSan`).

## راستی‌آزمایی
* `make test-vec`: تست‌های واحد `cj_note_vec_v1` و `cj_note_vec_hook_v1` و تست دودی `smoke_notes_search.sh` سبز هستند.
* `make test-vec-san`: اجرای `ASan`/`UBSan` بدون خطا با `TEST_CJ_NOTE_VEC_HOOK_V1_OK`.
* `make -j` و `scripts/smoke_note_comment.sh`: بیلد و سناریوی پایهٔ یادداشت/کامنت پاس شده‌اند.
