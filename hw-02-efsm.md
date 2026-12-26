# از فاصله تا سرعت

فاصلهٔ d به سانتی‌متر، سرعت نمایشی v و حالت رانندگی m متغیرهای مدل‌اند. حد تعقیب g در حالت عادی ۱۲۰ و در حالت بارانی ۱۶۰ است. ورودی فاصله باید حداکثر ۲۵۰ میلی‌ثانیه قدمت داشته باشد.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Cruise : run and d >= g
    Idle --> Follow : run and 50 <= d < g
    Cruise --> Follow : d < g
    Follow --> Cruise : d >= g + 10
    Cruise --> Idle : cancel
    Follow --> Idle : cancel
    state safety <<choice>>
    Cruise --> safety : trip
    Idle --> safety : trip
    Follow --> safety : trip
    safety --> Brake : d <= 35
    safety --> Fault : stale or invalid
    Brake --> Idle : fresh and d >= 50 and reset
    Fault --> Idle : fresh and d >= 50 and reset
    Brake --> Fault : stale
    Fault --> Brake : fresh and d <= 35
```

شرط خطر پیش از فرمان عادی بررسی می‌شود. اولین نمونهٔ معتبر، پایان انتظار راه‌اندازی است. اگر نمونه نرسد، بعد از ۲۵۰ میلی‌ثانیه خطا داریم. در هر گام ۲۰ میلی‌ثانیه‌ای، v حداکثر یک واحد زیاد یا سه واحد کم می‌شود. توقف، خطا و ترمز فوراً خروجی مدل را صفر می‌کنند. فاصلهٔ ۱۰ سانتی‌متری بین ورود و خروج از تعقیب جلوی عوض شدن پی‌درپی وضعیت را می‌گیرد.
