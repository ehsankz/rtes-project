# وقفهٔ حسگر

در [برنامهٔ برد](sketch.ino) هر دو لبهٔ پایهٔ ۱۸ به [echo_edge](main.c) وصل‌اند. ثبت زمان با شمارندهٔ میکروثانیه‌ای انجام می‌شود.

```c
// ISR pseudocode
if (echo_high) {
    rising_us = now_us;
    rising_seen = true;
} else if (rising_seen) {
    width = now_us - rising_us;
    publish_sample(width, now_ms);
    rising_seen = false;
}
```

لبهٔ نزولی بدون شروع نادیده گرفته می‌شود. در کد واقعی، بخش بحرانی کوتاه از نمونهٔ مشترک محافظت می‌کند. نوشتن روی LCD و تصمیم دربارهٔ ترمز بیرون وقفه است. اگر پالس قطع شود، ناظر بدون منتظر ماندن برای لبهٔ بعدی، با قدیمی شدن نمونه خطا می‌دهد.
