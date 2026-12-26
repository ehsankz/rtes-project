# جلسهٔ ۳ | خط تولید و ناظر توقف

```mermaid
stateDiagram-v2
    state Sorter {
        [*] --> Ready
        Ready --> Travel : load
        Travel --> Divert : arrival
        Divert --> Return : count once
        Return --> Ready : retracted
        --
        [*] --> Enabled
        Enabled --> Latched : falling edge or low level
        Latched --> Enabled : released and reset
    }
```

وقفهٔ کلید قرمز مستقل از سیکل عادی ثبت می‌شه. در هر نوبت کنترل، ابتدا وضعیت ناظر بررسی می‌شه. اگر ناظر قفل باشه، ماشین حرکت به Ready برمی‌گرده و تا بازنشانی، خروجی‌ها در وضعیت توقف می‌مونن.

اگر توقف هم‌زمان با پایان تفکیک نمونه‌برداری بشه، شمارنده افزایش پیدا نمی‌کنه. اگه قطعه قبلاً شمرده شده و جک داره برمی‌گرده، عدد ثبت‌شده حفظ می‌شه. قطعهٔ نیمه‌کاره بعد از بازنشانی خودکار وارد چرخه نمی‌شه.
