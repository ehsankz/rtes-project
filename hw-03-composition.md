# دو ماشین هم‌زمان

ماشین حرکت بین توقف، کروز و تعقیب جابه‌جا می‌شود. ماشین ناظر مستقل از درخواست حرکت، سن آخرین نمونه و فاصله را بررسی می‌کند.

```mermaid
stateDiagram-v2
    state Controller {
        [*] --> Idle
        Idle --> Cruise : run
        Cruise --> Follow : near
        Follow --> Cruise : far
        Follow --> Idle : cancel or trip
        Cruise --> Idle : cancel or trip
        --
        [*] --> Waiting
        Waiting --> Clear : valid and clear
        Waiting --> Fault : timeout
        Waiting --> Brake : danger
        Clear --> Fault : stale
        Clear --> Brake : danger
        Brake --> Fault : stale
        Fault --> Brake : danger
        Fault --> Clear : safe reset
        Brake --> Clear : safe reset
    }
```

هر دو ماشین با یک نمونه و یک ساعت منطقی اجرا می‌شوند. ناظر اول به‌روز می‌شود و در حالت خطر، حرکت را به توقف می‌برد. اگر در یک گام هم کلید شروع زده شود و هم فاصله ۳۰ باشد، چراغ قرمز روشن می‌شود. رفع خطر فقط اجازهٔ بازنشانی می‌دهد. برای حرکت دوباره یک فشار مجزای کلید لازم است.
