# EcoSort: Pan-Tilt Atık Ayırma Mekanizması

🇬🇧 [English version](README.md)

Atığı dört bölmeden birine yönlendiren, özgün tasarımlı, 3D baskı pan-tilt mekanizması ve STM32 gömülü yazılımı. Kamera tabanlı atık ayırma sistemi **EcoSort**'un hareket kontrol birimidir.

[![Demo videosunu izle](https://img.youtube.com/vi/lybplBNGlkQ/hqdefault.jpg)](https://youtube.com/shorts/lybplBNGlkQ)

▶️ **[Mekanizmayı çalışırken izleyin](https://youtube.com/shorts/lybplBNGlkQ)**
- **mekanizmanın videosuna ulaşmak için: https://youtube.com/shorts/Kmis3968g-Q?si=oxwkbyOPEoT07ArG

# pan-tilt-mechanism

- **STM32 mikrodenetleyici üzerinde HAL kütüphanesi kullanılarak pan-tilt servo motor kontrol sistemi geliştirildi. \n
- **Mekanizmanın 3D modeli Fusion 360 ortamında tasarlanarak 3D yazıcıdan üretildi.
- **Sero motorlar olarak MG996R yüksek torklu servo motor kullanıldı.
- **UART üzerinden komut satırı arayüzü tasarlandı bu sayede kullanıcının servo açılarını kontrol edebilmesi sağlandı.
- **Timer/PWM konfigürasyonu ve komut doğrulama protokolü (ACK) uçtan uca kodlandı.

## Öne çıkanlar

- **Uçtan uca geliştirme:** mekanik tasarım, 3D baskı, besleme ve kablolama, gömülü yazılım
- **Donanımsal PWM:** TIM1 ile 1 µs zamanlayıcı çözünürlüğünde 50 Hz servo sinyali
- **Kontrollü hareket:** titreşimi sınırlamak için eksen bazında ayarlanmış gecikmelerle derece derece ilerleme
- **UART komut protokolü:** sabit uzunluklu çerçeve, yankı ile onay, tekrar eden komutu eleme
- **Komut satırı arayüzü:** seri terminalden servo açılarını elle kontrol etme

## Sistem yapısı

```mermaid
flowchart LR
    CAM[Kamera] --> PC["Bilgisayar: Python<br/>YOLOv11n-cls"]
    PC -- UART --> MCU[STM32F103C8T6]
    MCU -- PWM --> SERVO[2x MG996R]
    SERVO --> MECH[Pan-tilt mekanizması]
```

Bilgisayar tarafında yaklaşık 7.000 görselle eğitilen bir YOLOv11n sınıflandırma modeli atığı tanır ve ilgili bölme komutunu gönderir. **Bu depo mekanizmayı ve gömülü yazılımı kapsar**; model ayrı bir depoda yayımlanacaktır.

## Donanım

| Bileşen         | Detay                                      |
|-----------------|--------------------------------------------|
| Mikrodenetleyici| STM32F103C8T6 (Blue Pill), 16 MHz          |
| Eyleyiciler     | 2x MG996R yüksek torklu servo              |
| Besleme         | Servolar ve kart için 5 V / 3 A adaptör    |
| Filtreleme      | 1000 µF kondansatör                        |
| Mekanik         | Fusion 360 ile tasarım, 3D baskı           |

### Pin bağlantıları

| Pin  | İşlev                        |
|------|------------------------------|
| PA8  | Pan servo (TIM1_CH1)         |
| PA9  | Tilt servo (TIM1_CH2)        |
| PA2  | USART2 TX                    |
| PA3  | USART2 RX                    |
| PC13 | Durum LED'i (hazır / meşgul) |

USB-UART dönüştürücü dahil tüm GND hatları ortak olmalıdır.

## Haberleşme protokolü

115200 baud, 8N1. Her çerçeve 10 bayttır: 6 karakter komut, 3 karakter ACK kodu ve `\n`. Örnek: `BOLME1abc\n`

| Komut    | Bölme | Pan  | Tilt |
|----------|-------|------|------|
| `BOLME1` | 1     | 45°  | 45°  |
| `BOLME2` | 2     | 135° | 45°  |
| `BOLME3` | 3     | 45°  | 135° |
| `BOLME4` | 4     | 135° | 135° |

1. Mekanizma bölmeye döner ve atığın düşmesi için 3 sn bekler.
2. Home pozisyonuna (90°, 90°) döner.
3. Kart, işlemin bittiğini çerçeveyi geri göndererek onaylar.

Son işlenen çerçeve tekrar gelirse (örneğin ACK kaybolduğunda) kart hareket etmez; `ack` ve ardından çerçeveyi gönderir.

## Komut satırı arayüzü

Manuel moda `ECOCMDxyz` ile girilir (`xyz` ACK kodudur). Her girdi `\n` ile biter.

| Komut    | Açıklama                                     |
|----------|----------------------------------------------|
| `PANACI` | Pan açısını ayarlar (üç haneli, örn. `045`)  |
| `TLTACI` | Tilt açısını ayarlar (üç haneli, örn. `135`) |
| `HOME00` | Home pozisyonuna döner                       |
| `EXIT00` | Manuel moddan çıkar                          |

Açı girme ekranından `EXT` ile çıkılır.

## Depo yapısı

```
Core/                  Uygulama kaynak ve başlık dosyaları
Drivers/               STM32 HAL ve CMSIS
hardware/stl/          3D baskı parçaları
EcoSort_DemoV1.ioc     STM32CubeMX yapılandırması
```

## Kurulum

1. `hardware/stl/` içindeki parçaları basıp mekanizmayı birleştirin.
2. Projeyi STM32CubeIDE'ye aktarın.
3. Derleyip ST-Link ile yükleyin.
4. 115200 baud seri terminal açıp komut gönderin.

## Geliştirme planı

- Kesme/DMA tabanlı UART alımı
- Bloklamayan servo hareketi
- Görüntü sınıflandırma modelinin ayrı depoda yayımlanması
