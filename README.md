# GeigerMonitor (Qt/C++)

Prosta, wieloplatformowa aplikacja Qt/C++ do wizualizacji zliczeń z licznika Geigera odbieranych przez port szeregowy.

## Funkcje

- **Odczyt z portu szeregowego** przy użyciu `QSerialPort`
- **Interfejs Qt Widgets** (lista dostępnych portów, przycisk Połącz/Rozłącz)
- **Wyświetlanie zliczeń** jako log tekstowy
- **Obliczanie CPM (Counts Per Minute)** na podstawie próbek z ostatnich 60 s  
  (założenie: każda linia z portu to liczba impulsów z ostatniej sekundy)

## Wymagania

- Qt 5 lub Qt 6 z modułami:
  - `Widgets`
  - `SerialPort`
- CMake ≥ 3.16
- Kompilator C++17

## Budowanie – Linux

Zainstaluj Qt i moduł serial:

```bash
sudo apt update
sudo apt install -y qtbase5-dev qtserialport5-dev cmake build-essential
```

Następnie w katalogu projektu:

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
./GeigerMonitor
```

## Budowanie – Windows

1. Zainstaluj Qt (np. przez Qt Online Installer) z modułami Widgets i SerialPort.
2. Otwórz "Qt x.x.x for Desktop (MSVC lub MinGW)" wiersz polecenia.
3. W katalogu projektu:

```bat
mkdir build
cd build
cmake .. -G "Ninja"
cmake --build .
```

Aby uzyskać samodzielne `.exe`, uruchom `windeployqt` na wygenerowanym pliku `GeigerMonitor.exe` (zależnie od wersji Qt).

## Format danych z licznika

Aplikacja zakłada, że z portu szeregowego przychodzą linie z pojedynczymi liczbami całkowitymi, np.:

```
0
0
0
1
1
1
2
0
1
1
0
3
0
1
```

Każda linia to liczba impulsów w pewnym krótkim przedziale czasu (domyślnie 1 sekunda).  
Program liczy CPM jako **sumę wartości z ostatnich 60 sekund**.

## Automatyczne buildy (GitHub Actions)

W katalogu `.github/workflows` znajduje się przykładowy workflow:

- **Linux**:
  - buduje aplikację przy użyciu CMake
  - tworzy AppDir i AppImage przy pomocy `linuxdeploy`/`linuxdeployqt`
- **Windows**:
  - instaluje Qt przy użyciu akcji `install-qt-action`
  - buduje `.exe` i pakuje je jako artefakt

Po skopiowaniu projektu do repozytorium GitHub i włączeniu GitHub Actions, workflow zbuduje artefakty po każdym pushu taga z wersją (np. `v0.1.0`).

## Skrypt release (build + tag + push)

W katalogu `scripts` znajduje się prosty skrypt `release.sh`, który:

- podbija numer wersji w pliku `VERSION` (domyślnie część PATCH: `X.Y.Z → X.Y.(Z+1)`),
- buduje projekt w trybie Release przy użyciu CMake,
- tworzy commit `Release vX.Y.Z`,
- tworzy tag `vX.Y.Z`,
- wypycha commit i tag na `origin`.

Pre‑requisity:

- repozytorium jest zainicjowane jako git,
- ustawiony jest remote `origin` wskazujący na GitHub,
- wszystkie zmiany są zacommitowane (clean working tree),
- masz uprawnienia do pushowania do `origin`.

Nadanie prawa wykonywalności (raz):

```bash
chmod +x scripts/release.sh
```

Wykonanie release (domyślnie bump PATCH):

```bash
./scripts/release.sh
```

Albo:

```bash
./scripts/release.sh --minor   # bump MINOR
./scripts/release.sh --major   # bump MAJOR
```

Po udanym działaniu:

- plik `VERSION` zawiera nową wersję,
- w repozytorium jest commit `Release vX.Y.Z`,
- utworzony i wypchnięty jest tag `vX.Y.Z`,
- GitHub Actions (workflow `build.yml`) automatycznie buduje AppImage i paczkę dla Windowsa jako artefakty dla tego taga.

## Android (plan)

Kod jest oparty na Qt Widgets i `QSerialPort`, więc w przyszłości można:

- przeportować UI na Qt Quick/QML (lepsze pod Androida),
- zbudować apkę z użyciem narzędzi Qt dla Androida.

Na razie projekt skupia się na desktop (Linux/Windows).

