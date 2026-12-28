<p align="center">
  <img src="data/persian-calendar.svg" alt="Persian Calendar logo" width="120">
</p>

# تقویم جلالی برای پنل Xfce | Persian Calendar for Xfce

[![مجوز: GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-blue.svg)](LICENSE)

[فارسی](#فارسی) · [English](#english)

---

## فارسی

**تقویم جلالی** یک افزونهٔ بومی، سبک و ایمن برای پنل Xfce است که تاریخ شمسی را همراه با معادل قمری و میلادی، مناسبتها و تعطیلات رسمی ایران، رخدادها و یادداشتهای شخصی، یادآوریها و نمای کامل سال نشان میدهد. این پروژه بهطور کامل با زبان **C17** (GNU17)، GTK 3، libxfce4panel 2 و xfconf نوشته شده و هیچ وابستگی به Kotlin، Rust، ++C یا مفسر اسکریپتی ندارد.

- **نسخه:** 1.0.0
- **مجوز:** GPL-3.0-or-later
- **زبان پیشفرض رابط:** فارسی
- **کانال xfconf:** `persian-calendar` (سازگار با تنظیمات موجود)

### نماها

| نمای ماه (نوار ابزار آیکونی و تعطیلات پیش رو) | نمای کامل سال (همهٔ ۱۲ ماه) |
| --- | --- |
| ![نمای ماه تقویم جلالی با نوار ابزار فقط‌آیکونی و بخش تعطیلات پیش رو](docs/screenshots/popup-fa.png) | ![نمای کامل سال با نمایش هر ۱۲ ماه بدون پیمایش](docs/screenshots/year-fa.png) |

| تنظیمات (بخش بالا) | تنظیمات (بخش پایین) |
| --- | --- |
| ![تنظیمات تقویم](docs/screenshots/config-fa.png) | ![تنظیمات پوسته، زبان و یادآوری](docs/screenshots/config-fa-bottom.png) |

| مدیریت رخدادهای شخصی | جستجو و پرش به تاریخ | نمای انگلیسی |
| --- | --- | --- |
| ![مدیریت رخدادهای شخصی](docs/screenshots/events-fa.png) | ![جستجو و پرش به تاریخ](docs/screenshots/search-fa.png) | ![نمای انگلیسی با نوار ابزار فقط‌آیکونی و تعطیلات پیش رو](docs/screenshots/popup-en.png) |

| افزودن/ویرایش رخداد | انتخاب تاریخ |
| --- | --- |
| ![افزودن یا ویرایش رخداد با ورود تاریخ و گزینه تکرار سالانه](docs/screenshots/event-editor-fa.png) | ![انتخابگر تاریخ شمسی/قمری/میلادی](docs/screenshots/event-picker-fa.png) |

### فهرست امکانات

#### تقویم و نمایش
- پیادهسازی کامل و بومی با C17/GNU17؛ هستهٔ تقویم بدون وابستگی به GTK/GLib در `core/`
- نمایش تاریخ شمسی در پنل با ۱۰ قالب آماده و قالب سفارشی با کدهای `%A %d %m %B %Y %y`، `%hd %hm %hB %hY` (قمری) و `%gd %gm %gB %gY` (میلادی)
- تبدیل دقیق شمسی/قمری/میلادی، اصلاح کبیسهٔ شمسی و روزهای ماه قمری
- فونت پیشفرض **وزیرمتن (Vazirmatn)** با امکان انتخاب فونت و اندازهٔ دلخواه و رنگ جداگانه برای روزهای عادی و تعطیل
- پاپآپ تقویم ماهانه با نمایش زیرتاریخ قمری و میلادی در هر خانه، چیدمان راستبهچپ و ستون رخدادهای روز
- نوار ابزار فقط‌آیکونی در سربرگ پاپ‌آپ شامل **امروز**، **جستجو**، **رخدادها**، **تنظیمات** و **تغییر پوسته**؛ همهٔ دکمه‌ها راهنمای ابزار و نام دسترس‌پذیر دارند
- مناسبتهای رسمی ایران از تقویمهای خورشیدی، قمری و میلادی همراه با نشان «تعطیل»
- دکمهٔ **امروز** و کلید میانبر `T` / `Home` برای بازگشت به امروز
- **جستجو و پرش به تاریخ** برای تاریخهای شمسی، میلادی و قمری با ارقام فارسی/عربی/ASCII، قالب عددی با جداکنندههای `/ - . ,` یا نام ماه (مثل `۱۵ مهر ۱۴۰۴` و `2 July 2024`)، تشخیص خودکار یا انتخاب صریح تقویم
- بستن با کلید `Esc`، بستن با از دست رفتن تمرکز، و باز شدن پاپ‌آپ دقیقاً زیر ویجت پنل (یا کنار آن در پنل عمودی) با تطبیق در محدودهٔ کار نمایشگر
- بهخاطرسپاری آخرین ماه، سال، روز انتخابشده و نمای باز هنگام بسته بودن پاپآپ
- تولتیپ پنل با نام ماه جاری، معادل قمری/میلادی و شمارش روزهای باقیمانده تا تعطیلی بعدی
- **نمای کامل سال** با ۱۲ کارت ماه فشرده، برچسب ماه‌های میلادی، نشانگر امروز/تعطیل/انتخاب، هایلایت ماه جاری، پرش به ماه با کلیک روی عنوان ماه و بازگشت به ماه جاری با کلیک روی عنوان سال؛ هر ۱۲ ماه در نمایشگرهای معمولی بدون نیاز به پیمایش عمودی دیده می‌شوند و اندازه و جایگاه پاپ‌آپ همیشه با محدودهٔ کاری نمایشگر تطبیق داده می‌شود و دکمهٔ «ماه» همیشه در دسترس است
- پشتیبانی از پنل افقی، عمودی و deskbar با چیدمان متناسب با اندازهٔ پنل و آیکون اختیاری تقویم
- گزینهٔ دکمهٔ تغییر پوسته در سربرگ پاپآپ

#### رخدادها، یادداشت و یادآوری
- **رخدادها و یادداشت‌های شخصی** با تاریخ شمسی، قمری یا میلادی، امکان تعطیل بودن، و تکرار سالانه با گزینهٔ تیک «تکرار سالانه (هر سال)»؛ ذخیره در `~/.config/xfce4/persian-calendar/events.ini` با احترام به `XDG_CONFIG_HOME`
- مدیر رخدادها برای افزودن، ویرایش و حذف رخدادها با اعتبارسنجی تاریخ و روزهای هر ماه؛ ورود دستی تاریخ به قالب `YYYY/MM/DD` (و `MM/DD` برای رخداد سالانه) با پشتیبانی ارقام فارسی/عربی/ASCII، یا انتخاب تاریخ از **انتخابگر تقویم** با ناوبری ماه/سال، دکمهٔ امروز و هماهنگی خودکار با تقویم انتخابی
- **یادآوری رخدادها** بهصورت اعلان دسکتاپ از طریق GDBus و سرویس freedesktop (بدون وابستگی به libnotify)، با تنظیم تعداد روز قبل از رخداد (`0..30` روز) و جلوگیری از تکرار اعلان در همان روز
- نمایش رخدادهای رسمی و شخصی در کنار هم در ستون کناری با نشان نوع منبع (خورشیدی/قمری/میلادی/شخصی) و یادداشت
- نمایش **تعطیلات پیش رو** در پایین ستون کناری پاپ‌آپ همراه با نام مناسبت، فاصلهٔ روزها و تاریخ شمسی، هماهنگ با تولتیپ پنل

#### تنظیمات، پوسته و دسترسپذیری
- **تعدیل تاریخ قمری** از `-2` تا `+2` روز که در تاریخها، مناسبتها، جستجو و یادآوریها اعمال میشود
- **پوستهٔ خودکار/روشن/تیره** با پیروی از پوستهٔ GTK سیستم، تشخیص پوستهٔ کنتراست بالا و پالت مناسب، و دکمهٔ چرخش پوسته در سربرگ
- گفتگوی تنظیمات مدرن راست‌به‌چپ با پیش‌نمایش زندهٔ قالب تاریخ؛ بازشدن از دکمهٔ چرخ‌دنده در نوار ابزار پاپ‌آپ یا راست‌کلیک → **Properties**
- **منوی کپیرایت راستکلیک** روی هر خانهٔ روز یا سال برای کپی تاریخ شمسی، قمری، میلادی یا قالب سفارشی در کلیپبورد
- **دسترسپذیری:** نام دسترسپذیر برای دکمههای ناوبری، عنوان سال/ماه و همهٔ خانههای روز (شامل تاریخ کامل و وضعیت تعطیلی)، حلقهٔ فوکوس قابل مشاهده، پشتیبانی از تمهای کنتراست بالا و ناوبری کامل با صفحهکلید (جهتنما، `PageUp`/`PageDown`، `T`/`Home`، `Esc`)
- **چندزبانه (i18n):** زبان مبدأ رشتهها فارسی است و کاتالوگ انگلیسی در `po/en.po` قرار دارد؛ افزودن زبان جدید فقط با اضافهکردن کد زبان به `po/LINGUAS` و ترجمهٔ فایل `.po` بدون نیاز به ابزار gettext انجام میشود (کامپایلر همراه `tools/compile-mo.py`)
- زبان رابط کاربری: `fa` (پیشفرض)، `en` یا `auto` (پیروی از زبان نشست)
- متغیر محیطی `PERSIAN_CALENDAR_LOCALEDIR` برای بارگذاری کاتالوگ از مسیر دیگر

#### یکپارچگی با Xfce و کارایی
- حفظ نام کانال `persian-calendar` و خصوصیات موجود `/displayFormat`، `/customFont`، `/customFormat`، `/holidayColor` و `/normalColor`
- خصوصیات جدید: `/language`، `/theme`، `/hijriOffset`، `/remindersEnabled`، `/reminderDays`، `/showIcon` و `/showThemeButton`
- گزینهٔ «درباره» با نام، نسخه، توضیح و مجوز؛ و میانبر برنامه `xfce4-panel --add=persian-calendar`
- کش کردن شبکهٔ ماه و اطلاعات ۱۲ ماه نمای سال؛ پاکسازی خودکار کش هنگام تغییر رخدادها، زبان یا تعدیل قمری
- اتصال امن به xfconf با مقداردهی اولیهٔ `xfconf_init()` در فرایند wrapper افزونههای پنل Xfce تا افزونه پس از نصب بدون خطا و بدون کرش بارگذاری شود

#### آزمون، CI، بستهبندی و مستندات
- آزمونهای واحد هسته، رخدادهای شخصی، تجزیهٔ تاریخ، آزمون مرزی fuzz و آزمون دودی رابط کاربری (`ui-smoke` که در نبود نمایشگر با کد ۷۷ رد میشود)
- ساخت با `-Werror` و ساخت با ASan/UBSan
- گردشکار GitHub Actions برای اعتبارسنجی desktop entry، اجرای آزمونها در Xvfb و ساخت و انتشار خودکار بستهٔ Debian (`.deb`) و آرشیو منبع در GitHub Releases هنگام تغییر نسخه
- بستهبندی Debian (فایلهای `debian/`)، ساخت آرشیو منبع بازتولیدپذیر با `ninja -C build release-tarball`، اسکریپت نصب `install.sh` و حذف `uninstall.sh`
- مستندات API هسته و افزونههای کمکی در `docs/API.md`

### نصب آسان

**نصب از بستهٔ Debian (GitHub Releases):**

بستهٔ آمادهٔ `.deb` به‌طور خودکار در صفحهٔ [Releases](https://github.com/behzad-njf/jalali-calendar/releases) منتشر می‌شود. فایل `xfce4-persian-calendar_*.deb` را دانلود و نصب کنید:

```sh
sudo apt install ./xfce4-persian-calendar_*.deb
xfce4-panel -r
```

سپس راست‌کلیک روی پنل → **Panel** → **Add New Items…** → **Persian Calendar**، یا اجرای `xfce4-panel --add=persian-calendar`. استفاده از `apt install ./file.deb` به‌جای `dpkg -i` وابستگی‌های لازم را به‌طور خودکار نصب می‌کند. بستهٔ منتشرشده روی Ubuntu 24.04 (سازگار با Ubuntu 24.04+ و Debian 13+ روی معماری amd64) ساخته می‌شود؛ برای توزیع‌های قدیمی‌تر از سورس با `./install.sh` نصب کنید.

نیازمندیهای ساخت:

- کامپایلر C با پشتیبانی C17 (مثل GCC 14 یا Clang 16)
- Meson نسخهٔ 1.0 یا جدیدتر و Ninja
- GTK 3.24+، GLib 2.80+، Gio، Pango
- libxfce4panel 4.18+، libxfce4ui 4.18+، libxfce4util، libxfconf
- pkg-config

روی Debian/Ubuntu:

```sh
sudo apt install meson ninja-build pkg-config libgtk-3-dev libglib2.0-dev \
  libxfce4panel-2.0-dev libxfce4ui-2-dev libxfce4util-dev libxfconf-0-dev
```

روی Arch:

```sh
sudo pacman -S --needed meson ninja pkgconf gtk3 glib2 \
  libxfce4panel libxfce4ui libxfce4util libxfconf
```

روی Fedora:

```sh
sudo dnf install meson ninja-build pkgconf gtk3-devel glib2-devel \
  libxfce4panel-devel libxfce4ui-devel libxfce4util-devel xfconf-devel
```

**روش پیشنهادی (یکمرحلهای):**

```sh
./install.sh
```

اسکریپت وابستگیها را بررسی میکند، پروژه را میسازد، آزمونها را اجرا میکند، فایلهای افزونه را در `/usr` نصب میکند، پنل Xfce را راهاندازی مجدد میکند و اگر افزونه از قبل در پنل نباشد آن را به پنل اضافه میکند. در صورت نیاز به رد کردن آزمونها:

```sh
./install.sh --skip-tests
```

نصب دستی با Meson (پیشوند باید `/usr` باشد تا افزونه در پوشهٔ افزونههای پنل Xfce قرار بگیرد):

```sh
meson setup build --prefix=/usr --buildtype=release
ninja -C build
meson test -C build --print-errorlogs
sudo meson install -C build --no-rebuild
xfce4-panel -r
```

اگر افزونه در پنل دیده نشد: راستکلیک روی پنل → **Panel** → **Add New Items…** → **Persian Calendar**، یا اجرای `xfce4-panel --add=persian-calendar`.

حذف افزونه:

```sh
sudo ./uninstall.sh
```

### ساخت، آزمون و بستهبندی

```sh
# ساخت انتشار
meson setup build --prefix=/usr --buildtype=release
ninja -C build
meson test -C build --print-errorlogs

# ساخت با خطا در صورت هر هشدار
meson setup build-werror --prefix=/usr -Dwerror=true
ninja -C build-werror
meson test -C build-werror --print-errorlogs

# ساخت با ASan/UBSan
meson setup build-asan --prefix=/usr --buildtype=debug \
  -Db_sanitize=address,undefined -Db_lto=false -Dwerror=true
ninja -C build-asan
meson test -C build-asan --print-errorlogs
```

آزمون `ui-smoke` بدون نمایشگر با کد خروج ۷۷ رد میشود؛ در CI زیر `xvfb-run` اجرا میشود. جزئیات گردشکار در `.github/workflows/ci.yml` است.

ساخت آرشیو منبع:

```sh
ninja -C build release-tarball
# dist/persian-calendar-1.0.0.tar.gz
```

ساخت بستهٔ Debian از داخل آرشیو یا مخزن:

```sh
dpkg-buildpackage -us -uc
```

بستهٔ `xfce4-persian-calendar` شامل کتابخانهٔ افزونه، فایل معرف پنل، میانبر برنامه، آیکون و کاتالوگهای ترجمه است.

برای انتشار خودکار، نسخه را در `meson.build` و `debian/changelog` یکسان افزایش دهید. پس از موفقیت آزمون‌ها، گردش‌کار CI تگ `v<version>` را می‌سازد و فایل‌های `.deb`، آرشیو منبع و `SHA256SUMS` را در GitHub Release منتشر می‌کند. برای اجرای دستی: تب **Actions** → **CI** → **Run workflow**.

### تنظیمات

راستکلیک روی افزونه → **Properties** وارد گفتگوی تنظیمات میشود. همهٔ مقادیر در کانال xfconf با نام `persian-calendar` ذخیره میشوند.

| خصوصیت | مقادیر | توضیح |
| --- | --- | --- |
| `/displayFormat` | `0..9` | قالب آمادهٔ تاریخ در پنل |
| `/customFormat` | رشتهٔ قالب | قالب سفارشی (وقتی گزینهٔ Custom انتخاب شود) |
| `/customFont` | رشتهٔ فونت Pango | فونت متن پنل (پیشفرض Vazirmatn) |
| `/normalColor` | `#rrggbb` | رنگ روزهای عادی |
| `/holidayColor` | `#rrggbb` | رنگ تعطیلات |
| `/language` | `auto`، `fa`، `en` | زبان رابط کاربری (پیشفرض `fa`) |
| `/theme` | `auto`، `light`، `dark` | پوستهٔ پاپآپ و گفتگوها |
| `/hijriOffset` | `-2..+2` | تعدیل تاریخ قمری به روز |
| `/remindersEnabled` | boolean | فعال بودن اعلان یادآوری رخدادها |
| `/reminderDays` | `0..30` | اعلان چند روز قبل از رخداد |
| `/showIcon` | boolean | نمایش آیکون تقویم کنار متن پنل |
| `/showThemeButton` | boolean | نمایش دکمهٔ تغییر پوسته در سربرگ پاپآپ |

کدهای قالب سفارشی:

| کد | معنی | کد | معنی |
| --- | --- | --- | --- |
| `%A` | نام روز هفته | `%Y` | سال شمسی ۴ رقمی |
| `%d` | روز شمسی | `%y` | سال شمسی ۲ رقمی با صفر پیشرو |
| `%m` | ماه شمسی با صفر پیشرو | `%B` | نام ماه شمسی |
| `%hd` / `%hB` / `%hY` | روز / نام ماه / سال قمری | `%hm` | ماه قمری با صفر پیشرو |
| `%gd` / `%gB` / `%gY` | روز / نام ماه / سال میلادی | `%gm` | ماه میلادی با صفر پیشرو |
| `%%` | علامت `%` | | |

خروجی عددی در رابط فارسی با ارقام فارسی و در رابط انگلیسی یا برای تاریخ میلادی با ارقام لاتین نمایش داده میشود. `%gB` نام کوتاه انگلیسی ماه میلادی (`Jan`..`Dec`) است.

### رخدادهای شخصی و یادآوریها

فایل رخدادهای شخصی:

```
$XDG_CONFIG_HOME/xfce4/persian-calendar/events.ini
```

(در حالت پیشفرض `~/.config/xfce4/persian-calendar/events.ini`)

این فایل با `GKeyFile` خوانده و نوشته می‌شود و هر رخداد یک گروه `[eventN]` با کلیدهای `calendar` (`jalali`، `hijri` یا `gregorian`)، `year`، `month`، `day`، `title`، `note` و `holiday` دارد. در رابط کاربری، تکرار سالانه با تیک **تکرار سالانه (هر سال)** فعال می‌شود و برنامه برای ذخیرهٔ آن مقدار `year=0` را در فایل می‌نویسد (یعنی رخداد هر سال در همان ماه و روز تکرار می‌شود). رخدادها را می‌توان از دکمهٔ **رخدادها** در پاپ‌آپ یا دکمهٔ **مدیریت رخدادهای شخصی…** در تنظیمات افزود، ویرایش یا حذف کرد. در پنجرهٔ رخداد، تاریخ را می‌توان به‌صورت دستی در کادر تاریخ (مثلاً `1404/07/15` یا `07/15` برای رخداد سالانه) نوشت یا با دکمهٔ **انتخاب از تقویم** از تقویم کوچک انتخاب کرد؛ تاریخ‌های نامعتبر پیش از ذخیره با پیام خطا رد می‌شوند.

یادآوری‌ها از طریق سرویس اعلان freedesktop (`org.freedesktop.Notifications.Notify` با GDBus) ارسال می‌شوند و هیچ وابستگی به libnotify ندارند. تعداد روزهای یادآوری در تنظیمات قابل تغییر است و هر رخداد در هر روز فقط یک بار اعلان می‌دهد. تولتیپ پنل همیشه شمارش روزهای باقی‌مانده تا تعطیلی بعدی را نشان می‌دهد و بخش **تعطیلات پیش رو** در پایین ستون کناری پاپ‌آپ همان اطلاعات را همراه با نام مناسبت و تاریخ شمسی نمایش می‌دهد.

### چندزبانهسازی (i18n)

رشتههای مبدأ رابط کاربری فارسی هستند (msgid) و ترجمهٔ انگلیسی در `po/en.po` قرار دارد. کاتالوگها از نوع gettext `.mo` هستند و با اسکریپت بدونوابستگی `tools/compile-mo.py` (فقط با Python 3) ساخته میشوند؛ نیازی به نصب `msgfmt` یا ابزارهای gettext نیست. زبان فعال در زمان اجرا از روی تنظیم `/language` انتخاب میشود و مستقل از زبان نشست سیستم است.

برای افزودن زبان جدید:

1. کد زبان (مثلاً `de`) را در `po/LINGUAS` اضافه کنید.
2. فایل `po/en.po` را به `po/de.po` کپی کنید و مقدار `msgstr`ها را ترجمه کنید.
3. پروژه را دوباره بسازید تا کاتالوگ `de.mo` ساخته و در `share/locale/de/LC_MESSAGES/de.mo` نصب شود.

برای آزمایش کاتالوگ از مسیر دیگر، متغیر `PERSIAN_CALENDAR_LOCALEDIR` را تنظیم کنید.

### ساختار پروژه

```
core/         کتابخانهٔ هستهٔ تقویم (C17 خالص، بدون GTK/GLib):
              تبدیل شمسی/قمری/میلادی، مناسبتها، قالببندی، i18n، API تاریخ
xfce/         رابط افزونهٔ پنل Xfce (GTK3 + libxfce4panel 2 + xfconf)،
              پوسته، ذخیرهٔ رخدادهای شخصی، تجزیهٔ تاریخ
data/         آیکون و فایل desktop
po/           کاتالوگهای ترجمه (انگلیسی همراه پروژه)
tools/        کامپایلر کاتالوگ .mo و ساخت آرشیو انتشار
tests/        آزمونهای هسته، fuzz، رخداد شخصی، تجزیهٔ تاریخ و ui-smoke
docs/         مستندات API و تصاویر راهنما
debian/       فایلهای بستهبندی Debian
```

هستهٔ تقویم بهصورت کتابخانهٔ استاتیک `pc_core_dep` ساخته میشود و افزونهٔ Xfce اولین رابط آن است؛ میزکارها یا برنامههای دیگر میتوانند مستقیماً از `core/` استفاده کنند.

### مستندات API

فایل `docs/API.md` API هستهٔ بدون رابط گرافیکی (`pc-dateinfo.h`، `pc-format.h`، `pc-i18n.h` و توابع تبدیل) و کمکیهای سمت رابط (`xfce/pc-user-events.h`، `xfce/pc-dateparse.h` و `xfce/pc-theme.h`) را مستند میکند. برای اتصال از Meson:

```meson
subdir('path/to/persian-calendar/core')
executable('my-calendar', 'main.c', dependencies: [pc_core_dep])
```

### مشارکت و پورت به میزکارهای دیگر

از مشارکت‌ها در این پروژه استقبال می‌شود؛ چه رفع اشکال، بهبود رابط کاربری، افزودن ویژگی، ترجمه، مستندسازی، آزمون، بسته‌بندی، و چه پورت کردن تقویم برای میزکارهایی مانند GNOME، KDE Plasma، Cinnamon، MATE، LXQt، پنل‌های Wayland یا ساخت یک برنامهٔ مستقل GTK.

- **پورت به میزکار دیگر:** هستهٔ تقویم در `core/` کاملاً مستقل از GTK/GLib و بدون وابستگی به Xfce است و به‌صورت کتابخانهٔ استاتیک `pc_core_dep` ساخته می‌شود. API عمومی آن در `docs/API.md` مستند شده است. برای پورت می‌توانید یک frontend جدید (مثلاً در پوشه‌ای جداگانه مانند `gnome/` یا `kde/`) بسازید که از همین API استفاده کند، بدون آنکه به قابلیت‌های افزونهٔ Xfce آسیب برسد. رفتار پنجره‌ها و پاپ‌آپ‌ها در Wayland نیز باید جداگانه آزمایش شود.
- **بهبود و ویژگی جدید:** لطفاً پیش از تغییرات بزرگ، یک issue برای هماهنگی باز کنید تا رویکرد پیشنهادی با معماری پروژه و تنظیمات موجود xfconf سازگار بماند.
- **پیش از ارسال تغییرات:** با `meson setup build && ninja -C build && meson test -C build --print-errorlogs` بسازید و آزمایش کنید؛ در صورت امکان ساخت با `-Werror` و ASan/UBSan را نیز اجرا کنید. کدها باید C17/GNU17 خالص، سازگار با مجوز GPL-3.0-or-later، بدون وابستگی اجرایی اضافه و با حفظ کانال `persian-calendar` و خصوصیات موجود xfconf باشند. برای تغییرات رابط کاربری در صورت امکان آزمون، ترجمه در `po/en.po` و تصویر به‌روز در `docs/screenshots/` اضافه کنید.
- **گزارش اشکال:** شمارهٔ نسخه، توزیع، نسخهٔ Xfce/GTK، مراحل بازتولید و خروجی ترمینال را در گزارش بنویسید.
- **ترجمه:** برای افزودن زبان جدید، مراحل بخش [چندزبانه‌سازی](#چندزبانهسازی-i18n) را دنبال کنید.
- **پورت یا افزونهٔ جدید:** اگر پورت یا ابزار خود را منتشر کردید، آن را معرفی کنید تا در README پیوند داده شود.

### مجوز

این پروژه تحت مجوز **GPL-3.0-or-later** منتشر میشود. متن کامل مجوز در فایل `LICENSE` قرار دارد. دادههای مناسبتها و جداول تبدیل تقویم نیز تحت همین مجوز ارائه میشوند.

---

## English

**Persian Calendar** is a lightweight, native and crash-safe Xfce panel plugin that shows the Jalali (Persian) date together with Hijri (Islamic) and Gregorian equivalents, official Iranian events and holidays, personal events and notes, desktop reminders and a full-year overview. It is written entirely in **C17** (GNU17) with GTK 3, libxfce4panel 2 and xfconf — no Kotlin, Rust, C++ or scripting runtime.

- **Version:** 1.0.0
- **License:** GPL-3.0-or-later
- **Default UI language:** Persian (`fa`)
- **xfconf channel:** `persian-calendar` (existing settings are preserved)

### Screenshots

| Month view (icon toolbar & upcoming holidays) | Full-year view (all 12 months) |
| --- | --- |
| ![Jalali month view with icon-only toolbar and upcoming holidays sidebar](docs/screenshots/popup-fa.png) | ![Full-year view showing all 12 months without vertical scrolling](docs/screenshots/year-fa.png) |

| Settings (top) | Settings (scrolled) |
| --- | --- |
| ![Calendar settings](docs/screenshots/config-fa.png) | ![Theme, language and reminders settings](docs/screenshots/config-fa-bottom.png) |

| Personal event manager | Search / jump to date | English UI |
| --- | --- | --- |
| ![Personal events manager](docs/screenshots/events-fa.png) | ![Search and jump to date](docs/screenshots/search-fa.png) | ![English month view with icon-only toolbar and upcoming holidays](docs/screenshots/popup-en.png) |

| Add/edit event | Date picker |
| --- | --- |
| ![Add or edit event with formatted date entry and yearly recurrence checkbox](docs/screenshots/event-editor-fa.png) | ![Jalali/Hijri/Gregorian date picker](docs/screenshots/event-picker-fa.png) |

### Features

#### Calendar and display
- Pure C17/GNU17 implementation; calendar core in `core/` has no GTK/GLib dependency
- Jalali date in the panel with 10 presets and a custom format using `%A %d %m %B %Y %y`, Hijri `%hd %hm %hB %hY` and Gregorian `%gd %gm %gB %gY`
- Accurate Jalali/Hijri/Gregorian conversions, Jalali leap-year handling and Hijri month lengths
- **Vazirmatn** default font with custom font family/size and separate normal and holiday colors
- Popup month calendar with Hijri and Gregorian sub-dates in every cell, RTL layout and a per-day events sidebar
- Icon-only toolbar in the popup header with **Today**, **Search**, **Events**, **Settings** and **Theme** buttons; every button has a tooltip and accessible name
- Official Iranian events from Jalali, Hijri and Gregorian calendars with a **Holiday** badge
- **Today** button and keyboard shortcut (`T` / `Home`)
- **Search / jump to date** for Jalali, Gregorian and Hijri dates, accepting Persian/Arabic/ASCII digits, numeric separators `/ - . ,`, and named months (for example `15 Tir 1404` or `2 July 2024`), with auto-detection or an explicit calendar selector
- `Esc` closes the popup, focus loss closes it, and the popup opens directly below the panel widget (or beside it on a vertical panel), clamped to the monitor work area without being repositioned by the window manager
- Remembers the last viewed month/year, selected day and year-view state while closed
- Panel tooltip starts with the current month name, shows Hijri/Gregorian info and counts down to the next holiday
- **Full-year view** with 12 compact month cards, Gregorian month labels, today/holiday/selected markers, current-month highlight, click a month title to jump to it and click the year title to return to the current month; all 12 months fit without vertical scrolling on normal displays, and the popup always fits within the monitor work area when opened, toggled or resized, with the **Month** toggle kept reachable
- Horizontal, vertical and deskbar panel support with size-aware layout and optional calendar icon
- Optional theme-switch button in the popup header

#### Events, notes and reminders
- **Personal events and notes** with Jalali, Hijri or Gregorian dates, optional holiday flag and yearly recurrence via a **Repeat yearly (every year)** checkbox, stored in `~/.config/xfce4/persian-calendar/events.ini` (respecting `XDG_CONFIG_HOME`)
- Event manager to add, edit and delete events with date validation; enter a date manually in `YYYY/MM/DD` format (or `MM/DD` for yearly events) with Persian/Arabic/ASCII digits, or use the **Pick from calendar** date picker with month/year navigation, a Today button and automatic conversion to the selected calendar
- **Desktop reminders** through GDBus and the freedesktop notification service (no libnotify dependency), configurable from `0` to `30` days before an event, de-duplicated per event per day
- Official and personal events shown together in the sidebar with source type (Jalali/Hijri/Gregorian/Personal) and note
- **Upcoming holidays** pinned to the bottom of the popup sidebar with event title, days remaining and Jalali date, matching the panel tooltip

#### Settings, themes and accessibility
- **Hijri adjustment** from `-2` to `+2` days applied to dates, events, search and reminders
- **Auto / Light / Dark theme** following the system GTK theme, high-contrast detection and palette, plus a header button to cycle themes
- Modern RTL settings dialog with live date-format preview, opened from the gear button in the popup toolbar or right-click → **Properties**
- **Right-click copy menu** on any day or year cell to copy Jalali, Hijri, Gregorian or custom-formatted dates to the clipboard
- **Accessibility:** accessible names for navigation/title/year buttons and all day cells (full date and holiday status), visible keyboard focus rings, high-contrast support and full keyboard navigation (arrows, `PageUp`/`PageDown`, `T`/`Home`, `Esc`)
- **i18n:** Persian source msgids, English catalog in `po/en.po`, and easy language addition by editing `po/LINGUAS` and adding a `.po` file; no gettext tooling required because `tools/compile-mo.py` compiles `.mo` catalogs with Python 3
- UI language: `fa` (default), `en` or `auto` (follow session locale)
- `PERSIAN_CALENDAR_LOCALEDIR` overrides the compiled-in catalog directory

#### Xfce integration and performance
- Keeps xfconf channel `persian-calendar` and existing properties `/displayFormat`, `/customFont`, `/customFormat`, `/holidayColor`, `/normalColor`
- New properties: `/language`, `/theme`, `/hijriOffset`, `/remindersEnabled`, `/reminderDays`, `/showIcon`, `/showThemeButton`
- About dialog with name, version, description and license; application launcher `xfce4-panel --add=persian-calendar`
- Cached month grid and 12-month year data, invalidated on event, language or Hijri-offset changes
- Safe xfconf startup: calls `xfconf_init()` before creating the channel, so the external Xfce panel wrapper process loads the plugin without criticals or crashes

#### Tests, CI, packaging and docs
- Unit tests for core logic, personal events, date parsing, fuzz-style boundary checks, and a UI smoke test (returns exit code 77 when no display is available)
- `-Werror` build and ASan/UBSan build
- GitHub Actions workflow validating the desktop entry, running tests under Xvfb, and building/publishing the Debian `.deb` package and source tarball to GitHub Releases when the version changes
- Debian packaging (`debian/`), reproducible source tarball target `ninja -C build release-tarball`, `install.sh` and `uninstall.sh`
- Reusable API documentation in `docs/API.md`

### Easy installation

**Install from the Debian package (GitHub Releases):**

A ready-to-install `.deb` is published automatically on the [Releases](https://github.com/behzad-njf/jalali-calendar/releases) page. Download `xfce4-persian-calendar_*.deb` and run:

```sh
sudo apt install ./xfce4-persian-calendar_*.deb
xfce4-panel -r
```

Then right-click the panel → **Panel** → **Add New Items…** → **Persian Calendar**, or run `xfce4-panel --add=persian-calendar`. Using `apt install ./file.deb` instead of `dpkg -i` pulls in the runtime dependencies automatically. Release packages are built on Ubuntu 24.04 (compatible with Ubuntu 24.04+ and Debian 13+ on amd64); on older distributions install from source with `./install.sh`.

Build requirements:

- C compiler with C17 support (GCC 14 / Clang 16 or newer)
- Meson >= 1.0 and Ninja
- GTK 3.24+, GLib 2.80+, Gio, Pango
- libxfce4panel 4.18+, libxfce4ui 4.18+, libxfce4util, libxfconf
- pkg-config

Debian / Ubuntu:

```sh
sudo apt install meson ninja-build pkg-config libgtk-3-dev libglib2.0-dev \
  libxfce4panel-2.0-dev libxfce4ui-2-dev libxfce4util-dev libxfconf-0-dev
```

Arch:

```sh
sudo pacman -S --needed meson ninja pkgconf gtk3 glib2 \
  libxfce4panel libxfce4ui libxfce4util libxfconf
```

Fedora:

```sh
sudo dnf install meson ninja-build pkgconf gtk3-devel glib2-devel \
  libxfce4panel-devel libxfce4ui-devel libxfce4util-devel xfconf-devel
```

**Recommended one-step install:**

```sh
./install.sh
```

The script checks dependencies, configures/builds the project, runs the tests, installs into `/usr`, restarts the Xfce panel and adds the plugin to the panel if it is not already there. To skip tests:

```sh
./install.sh --skip-tests
```

Manual Meson install (`/usr` prefix is required so the plugin lands in the Xfce panel plugin directory):

```sh
meson setup build --prefix=/usr --buildtype=release
ninja -C build
meson test -C build --print-errorlogs
sudo meson install -C build --no-rebuild
xfce4-panel -r
```

If the plugin is not visible, right-click the panel → **Panel** → **Add New Items…** → **Persian Calendar**, or run `xfce4-panel --add=persian-calendar`.

Uninstall:

```sh
sudo ./uninstall.sh
```

### Build, test and package

```sh
# Release build
meson setup build --prefix=/usr --buildtype=release
ninja -C build
meson test -C build --print-errorlogs

# Warnings as errors
meson setup build-werror --prefix=/usr -Dwerror=true
ninja -C build-werror
meson test -C build-werror --print-errorlogs

# ASan/UBSan
meson setup build-asan --prefix=/usr --buildtype=debug \
  -Db_sanitize=address,undefined -Db_lto=false -Dwerror=true
ninja -C build-asan
meson test -C build-asan --print-errorlogs
```

`ui-smoke` skips with exit code 77 when no display is available; in CI it runs under `xvfb-run`. See `.github/workflows/ci.yml` for the workflow details.

Source release tarball:

```sh
ninja -C build release-tarball
# dist/persian-calendar-1.0.0.tar.gz
```

Debian package (from the repository or extracted tarball):

```sh
dpkg-buildpackage -us -uc
```

The `xfce4-persian-calendar` package installs the plugin module, panel descriptor, application desktop entry, icon and compiled translation catalogs.

For an automatic release, bump the version in both `meson.build` and `debian/changelog`. After the tests pass, the CI workflow creates tag `v<version>` and publishes the `.deb`, source tarball and `SHA256SUMS` to a GitHub Release. To trigger it manually: **Actions** → **CI** → **Run workflow**.

### Configuration

Right-click the plugin → **Properties** to open settings. All values are stored in the xfconf channel `persian-calendar`.

| Property | Values | Description |
| --- | --- | --- |
| `/displayFormat` | `0..9` | Panel date format preset |
| `/customFormat` | format string | Used when the Custom preset is selected |
| `/customFont` | Pango font string | Panel label font (default Vazirmatn) |
| `/normalColor` | `#rrggbb` | Normal day label color |
| `/holidayColor` | `#rrggbb` | Holiday day label color |
| `/language` | `auto`, `fa`, `en` | UI language (default `fa`) |
| `/theme` | `auto`, `light`, `dark` | Popup/dialog theme |
| `/hijriOffset` | `-2..+2` | Hijri date adjustment in days |
| `/remindersEnabled` | boolean | Desktop event reminder notifications |
| `/reminderDays` | `0..30` | Notify this many days before events |
| `/showIcon` | boolean | Show calendar icon next to the panel label |
| `/showThemeButton` | boolean | Show theme-switch button in the popup header |

Custom format codes:

| Code | Meaning | Code | Meaning |
| --- | --- | --- | --- |
| `%A` | Weekday name | `%Y` | 4-digit Jalali year |
| `%d` | Jalali day | `%y` | 2-digit zero-padded Jalali year |
| `%m` | Zero-padded Jalali month | `%B` | Jalali month name |
| `%hd` / `%hB` / `%hY` | Hijri day / month name / year | `%hm` | Zero-padded Hijri month |
| `%gd` / `%gB` / `%gY` | Gregorian day / month name / year | `%gm` | Zero-padded Gregorian month |
| `%%` | Literal `%` | | |

Numeric output uses Persian digits in Persian UI mode and ASCII digits in English mode (and for Gregorian output). `%gB` is the short English Gregorian month name (`Jan`..`Dec`).

### Personal events and reminders

Personal events are stored at:

```
$XDG_CONFIG_HOME/xfce4/persian-calendar/events.ini
```

(default: `~/.config/xfce4/persian-calendar/events.ini`)

The file is read and written with `GKeyFile`; each event is an `[eventN]` group with keys `calendar` (`jalali`, `hijri` or `gregorian`), `year`, `month`, `day`, `title`, `note` and `holiday`. In the UI, yearly recurrence is controlled by the **Repeat yearly (every year)** checkbox; the program stores that as `year=0`, meaning the event repeats every year on the same month/day. Events can be added, edited or deleted from the **Events** button in the popup or **Manage Personal Events…** in settings. In the event dialog you can type a date into the date field (for example `1404/07/15`, or `07/15` for a yearly event) or choose one with **Pick from calendar**; invalid dates are rejected with an inline error before saving.

Reminders are delivered through the freedesktop notification service (`org.freedesktop.Notifications.Notify` via GDBus) with no libnotify dependency. The number of days before an event is configurable; reminders are de-duplicated so each event notifies once per day. The panel tooltip always shows the countdown to the next holiday, and the **Upcoming holidays** section at the bottom of the popup sidebar mirrors it with event titles and Jalali dates.

### i18n

Source UI strings are Persian (msgids) and `po/en.po` provides English. Catalogues are gettext-compatible `.mo` files compiled by the bundled dependency-free `tools/compile-mo.py` (Python 3 only); `msgfmt` or other gettext tools are not required. The runtime language comes from the `/language` setting, independent of the login session locale.

To add a language:

1. Add the language code (for example `de`) to `po/LINGUAS`.
2. Copy `po/en.po` to `po/de.po` and translate the `msgstr` entries.
3. Rebuild; `tools/compile-mo.py` compiles `de.mo` and Meson installs it to `share/locale/de/LC_MESSAGES/de.mo`.

Set `PERSIAN_CALENDAR_LOCALEDIR` to test catalogs from another directory.

### Project layout

```
core/         GUI-free pure C17 calendar core: Jalali/Hijri/Gregorian
              conversions, events, formatting, i18n loader, date-info API
xfce/         Xfce panel frontend (GTK3 + libxfce4panel 2 + xfconf),
              themes, personal-event storage, date parser
data/         Icon and desktop entry
po/           Translation catalogs (English included)
tools/        .mo catalog compiler and release tarball script
tests/        Core, fuzz, user-event, date-parse and UI smoke tests
docs/         API documentation and guide screenshots
debian/       Debian packaging files
```

The core is built as a static library (`pc_core_dep`) with no GTK/GLib dependency; the Xfce plugin is the first frontend, and other desktops or tools can link or wrap `core/` directly.

### API documentation

`docs/API.md` documents the reusable GUI-free core API (`pc-dateinfo.h`, `pc-format.h`, `pc-i18n.h` and conversion functions), plus frontend helpers (`xfce/pc-user-events.h`, `xfce/pc-dateparse.h`, `xfce/pc-theme.h`). With Meson:

```meson
subdir('path/to/persian-calendar/core')
executable('my-calendar', 'main.c', dependencies: [pc_core_dep])
```

### Contributing and desktop ports

Contributions are welcome — bug fixes, UI/UX improvements, new features, translations, documentation, tests, packaging, and ports to other desktops such as GNOME, KDE Plasma, Cinnamon, MATE, LXQt, Wayland-based panels, or a standalone GTK application.

- **Porting to another desktop:** the calendar core in `core/` is GUI-free, has no GTK/GLib or Xfce dependency, and is built as the static library `pc_core_dep`. Its public API is documented in `docs/API.md`. A port can add a new frontend (for example in `gnome/` or `kde/`) that links against the same core without affecting the Xfce plugin. Popup and window behavior on Wayland should be tested separately from the X11-anchored Xfce popup.
- **Features and improvements:** please open an issue to discuss larger changes before starting, so the approach fits the project architecture and existing xfconf settings.
- **Before submitting a change:** build and test with `meson setup build && ninja -C build && meson test -C build --print-errorlogs`; when possible, also run the `-Werror` and ASan/UBSan builds. Keep code pure C17/GNU17, GPL-3.0-or-later compatible, free of unnecessary runtime dependencies, and preserve the `persian-calendar` xfconf channel and existing properties. UI changes should include tests where applicable, translations in `po/en.po`, and updated screenshots in `docs/screenshots/` when relevant.
- **Bug reports:** include the app version, distribution, Xfce/GTK version, steps to reproduce, and terminal output if available.
- **Translations:** follow the [i18n](#i18n) section to add a new language.
- **Publishing a port or extension:** if you release a port or companion tool, share it so it can be linked from this README.

### License

This project is released under **GPL-3.0-or-later**. The full license text is in `LICENSE`. Event data and calendar conversion tables are provided under the same license.
