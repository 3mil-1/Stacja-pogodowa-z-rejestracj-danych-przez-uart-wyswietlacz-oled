# Stacja pogodowa z rejestracją danych przez UART (STM32 + PC)

Projekt systemu pomiarowego opartego na płytce **STM32 Nucleo-F446RE** oraz czujniku **BMP280**, przesyłającego pomiary własnym protokołem binarnym przez interfejs UART (ST-LINK Virtual COM Port) do aplikacji odbiorczej na PC napisanej w C++.

## Aktualny stan projektu (MVP / Sprint 1)

**Co już działa:**
- Odczyt parametrów kalibracyjnych (`0x88–0x9F`) oraz surowych pomiarów temperatury (`0xFA–0xFC`) i ciśnienia (`0xF7–0xF9`) z czujnika **BMP280** po magistrali **I2C1**.
- Kompensacja surowych odczytów 20-bitowych do jednostek fizycznych (setne °C oraz Pa) na podstawie wzorów z noty katalogowej Bosch.
- Pakowanie pomiarów w autorską ramkę binarną z bajtem startu, znacznikiem czasu (`HAL_GetTick()`), licznikiem ramek oraz 8-bitową sumą kontrolną i wysyłka przez **USART2** (115200 baud, 8N1).
- Aplikacja odbiorcza na PC (`reciver.cpp`) wykorzystująca własną **maszynę stanów (FSM)** do strumieniowego dekodowania ramek bajt po bajcie na żywo z portu COM (Windows), wraz z mechanizmem resynchronizacji bufora przy błędach transmisji.
- Generator testowy (`generaot.cpp`) symulujący strumień ramek wraz z celowymi zakłóceniami (uszkodzony bajt, ucięta ramka, śmieci z fałszywym bajtem startu).

**Plan na kolejne etapy:**
- Własny interfejs graficzny (wizualizacja pomiarów i wykresów w czasie bez gotowych bibliotek UI) / obsługa wyświetlacza OLED.
- Rozszerzenie o pomiar wilgotności (typ ramki `0x02`).

---

## Sprzęt i podłączenie

- **Mikrokontroler:** STM32 Nucleo-F446RE (STM32F446RET6)
- **Czujnik:** BMP280 (interfejs I2C, adres `0x76`)

| Pin BMP280 | Pin Nucleo-F446RE | Opis |
| :--- | :--- | :--- |
| `VCC` | `3V3` | Zasilanie 3.3 V |
| `GND` | `GND` | Masa |
| `SCL` (`SCK`) | `D15` (`PB8`) | `I2C1_SCL` (100 kHz) |
| `SDA` (`SDI`) | `D14` (`PB9`) | `I2C1_SDA` |
| `CSB` *(opcj.)* | `3V3` | Wybór trybu I2C |
| `SDO` *(opcj.)* | `GND` | Ustawienie adresu I2C na `0x76` |

Komunikacja z PC odbywa się przez wbudowany **USART2** (`PA2` TX / `PA3` RX) podłączony do ST-LINK Virtual COM Port (kabel USB).

---

## Format ramki binarnej

Liczby wielobajtowe przesyłane są w kolejności **Little-Endian**.

| Indeks | Pole | Rozmiar | Opis |
| :--- | :--- | :--- | :--- |
| `0` | Start | 1 B | Stały bajt synchronizacji `0xAA` |
| `1` | Typ | 1 B | `0x01` – temperatura, `0x02` – wilgotność, `0x03` – ciśnienie |
| `2` | Licznik | 1 B | Numer kolejny ramki (`0–255`) |
| `3..6` | Czas | 4 B | `uint32_t`, czas w ms od startu płytki (`HAL_GetTick()`) |
| `7` | Długość `N` | 1 B | Liczba bajtów danych (`2` dla temp/wilg, `4` dla ciśnienia) |
| `8..7+N` | Dane | `N` B | Temp: `int16_t` (setne °C), Wilg: `uint16_t` (setne %), Ciśn: `uint32_t` (Pa) |
| `8+N` | Suma kontrolna | 1 B | Suma bajtów od indeksu `1` do `7+N` (modulo 256) |

---

## Użyte biblioteki, narzędzia i dokumentacja

**Firmware (STM32):**
- **STM32CubeMX** + **STM32CubeIDE** (generacja konfiguracji zegarów i peryferiów)
- **STM32F4xx HAL Driver** (`HAL_I2C_Mem_Read`, `HAL_I2C_Mem_Write`, `HAL_UART_Transmit`, `HAL_GetTick`)
- Własna obsługa rejestrów i kalibracji czujnika **BMP280** (bez zewnętrznych bibliotek czujnika)

**Oprogramowanie PC (C++17):**
- Biblioteka standardowa C++ (`<iostream>`, `<vector>`, `<memory>`, `<fstream>`, `<cstdint>`)
- **Win32 API (`<windows.h>`)** — bezpośrednia obsługa portu szeregowego (`CreateFileA`, `SetCommState`, `ReadFile`)

**Dokumentacja techniczna:**
- Bosch Sensortec – *BMP280 Digital Pressure Sensor Datasheet* (`BST-BMP280-DS001`): mapa rejestrów, konfiguracja `ctrl_meas`, parametry kalibracyjne oraz 32-bitowe wzory kompensacji.
- STMicroelectronics – *UM1724* (Nucleo-64 User Manual), *RM0390* (STM32F446xx Reference Manual), *DS10693* (STM32F446RE Datasheet).

---

## Uruchomienie

1. **STM32:** otworzyć projekt w STM32CubeIDE, zbudować i wgrać na płytkę Nucleo-F446RE.
2. **PC:** sprawdzić numer portu COM płytki w Menedżerze urządzeń (np. `COM6`), skompilować i uruchomić odbiornik:
   ```powershell
   g++ -std=c++17 reciver.cpp -o reciver.exe
   .\reciver.exe
   ```

---

## Rejestr użycia narzędzi LLM

W projekcie wykorzystano asystenta LLM w następującym zakresie:
- **Generowanie fragmentów kodu:**
  - Funkcja pakowania i wysyłki ramek binarnych (`wyslij_ramke`) po stronie STM32.
  - Kod otwierania i konfiguracji portu szeregowego Win32 API w `main()` pliku `reciver.cpp` (`CreateFileA`, `DCB`, `COMMTIMEOUTS`, `ReadFile`).
  - Przystosowanie wzoru kompensacji ciśnienia z dokumentacji Bosch BMP280 (`BMP280_S32_t` → `int32_t`).
- **Wsparcie i konsultacje:**
  - Konfiguracja środowiska STM32CubeMX / STM32CubeIDE oraz diagnoza komunikacji I2C/UART.
  - Przegląd kodu (code review) samodzielnie napisanej maszyny stanów dekodera (`maszynastanow`) oraz logiki odczytu czujnika BMP280.
  - Pomoc w zredagowaniu niniejszego pliku `README.md`.