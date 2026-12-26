# جلسهٔ ۲ | شرط و زمان

دو ورودی آنالوگ داریم. ورودی رنگ به یک عدد بین ۰ تا ۴۰۹۵ تبدیل می‌شه. از ۲۰۴۸ به بالا آبی و بقیه قرمزن. اندازهٔ شبیه‌سازی‌شده بین ۱۰ تا ۹۰ میلی‌متره. قطعهٔ ۵۰ میلی‌متری هم بزرگ حساب می‌شه.

در لحظهٔ ورود، مشخصات قطعه در item و مسیرش در lane ذخیره می‌شن. زمان شروع هر مرحله در since قرار می‌گیره. بنابراین تغییر ولوم وسط کار روی قطعهٔ بعدی اثر می‌ذاره.

```mermaid
stateDiagram-v2
    [*] --> Ready
    Ready --> Travel : load / latch item and lane
    Travel --> Gate : elapsed >= 1500 ms
    state Gate <<choice>>
    Gate --> Straight : size >= 50
    Gate --> Left : small and red
    Gate --> Right : small and blue
    Left --> Return : after 800 ms / count L
    Right --> Return : after 800 ms / count R
    Straight --> Return : after 800 ms / count S
    Return --> Ready : after 500 ms
```

سه شاخهٔ خروجی بالا در کد با یک حالت Divert و سه مقدار lane پیاده شدن. زمان سپری‌شده با تفریق بدون علامت به دست میاد تا عبور ساعت از بیشترین عدد ۳۲ بیتی مشکل نسازه. در حالت عادی چرخه ۲٫۸ ثانیه طول می‌کشه. [ناظر توقف](hw-03-composition.md) روی همهٔ مراحل اولویت داره.
