# Mecatronică pe ESP32-C3

[English](README.md) · **Română**

Mini-tutore offline în limba română pentru [Waveshare ESP32-C3-LCD-0.71](https://docs.waveshare.com/ESP32-C3-LCD-0.71). Modelul rulează pe microcontroler și afișează răspunsul pe ecranul rotund de 160 × 160 pixeli și în terminalul USB.

**64 de teme · 128 de explicații și exemple · 398.976 de parametri · 4 MB de flash**

<p align="center">
  <img src="docs/home.png" width="160" alt="Meniul tutorelui">
  <img src="docs/pid0.png" width="160" alt="Prima pagină a explicației regulatorului PID">
  <img src="docs/pid1.png" width="160" alt="A doua pagină a explicației regulatorului PID">
</p>
<p align="center"><em>Previzualizări generate de codul de afișare al aplicației.</em></p>

## Fotografii de pe placă

<p align="center">
  <img src="docs/encoder-1.jpg" width="380" alt="Ecranul rotund cu prima pagină a definiției encoderului">
  <img src="docs/encoder-2.jpg" width="380" alt="Ecranul rotund cu ultima pagină a definiției encoderului">
</p>
<p align="center"><em>Răspunsul la „Ce este un encoder?”, pe două pagini.</em></p>

<p align="center">
  <img src="docs/serial-monitor.jpg" width="770" alt="Placa în fața ferestrei Serial Monitor, ambele cu răspunsul despre senzor">
</p>
<p align="center"><em>„Ce e un senzor?” în Serial Monitor, pe un PC cu Windows, cu finalul aceluiași răspuns pe ecranul plăcii. „Ozobot DRVKit” este numele dat portului de Arduino IDE, nu placa folosită.</em></p>

## Test pe alt PC

Dacă placa are deja aplicația instalată, ai nevoie doar de un cablu USB de date și de un terminal serial. Nu încărca alt program pe placă.

1. Conectează placa și așteaptă ecranul **Mecatronică**. Lasă BOOT liber în timpul conectării.
2. În [Arduino IDE](https://www.arduino.cc/en/software/), alege **Tools → Port** și selectează portul apărut la conectare. Pe Windows îl găsești și în **Device Manager → Ports (COM & LPT)**. Pe Linux caută `/dev/ttyACM*`, iar pe macOS `/dev/cu.usbmodem*`.
3. Deschide **Serial Monitor**. Selectează **115200 baud** și **Newline**. În alte terminale folosește 8N1, UTF-8 și ecou local dezactivat.
4. Trimite `:teme`, apoi `Ce este un encoder?`. Așteaptă răspunsul și semnul `>` înainte de următoarea întrebare.

> **Ce este un encoder?**<br>
> Un encoder transformă deplasarea sau poziția într-un semnal codificat.

| Ce trimiți | Ce primești |
| --- | --- |
| `:teme` | Lista numerotată a celor 64 de teme |
| `23` | Definiția regulatorului PID |
| `Cum functioneaza un regulator PID?` | Explicația în română, chiar dacă scrii fără diacritice |
| `Dă-mi un exemplu de PWM.` | Un exemplu numeric pentru factorul de umplere |
| `:repeta` | Reafișarea ultimului răspuns |
| `:ajutor` | Comenzile disponibile |

Fără terminal, apasă scurt **BOOT** după pornire. Apăsările succesive alternează definiția și exemplul, apoi trec la tema următoare. Ecranul schimbă pagina după 4,8 secunde. Dacă nu apare portul, încearcă un cablu de date și închide celelalte programe care folosesc placa.

## Ce poate face modelul

[Materialul de antrenare](lectii.txt) cuprinde senzori, acționări, reglare automată, comunicații, mecanisme și robotică. Fiecare rând conține o temă, denumirile alternative, o definiție și un exemplu.

Modelul de tip Llama a fost antrenat de la zero pe 6.399 de formulări generate din cele 128 de răspunsuri. Are 3 straturi, 4 capete de atenție, 2 capete KV, un vocabular de 981 de tokeni și un context de 48 de tokeni. Matricele de ponderi sunt cuantizate la 8 biți.

[Tutorele](tutor.c) recunoaște tema și tipul întrebării. Generează răspunsul cuvânt cu cuvânt și verifică secvența față de textul aprobat. Dacă diferă, încearcă o reformulare standard. Dacă nici aceasta nu produce răspunsul așteptat, refuză. Întrebările cu mai multe teme, conversațiile cu memorie și rezolvarea unor exerciții arbitrare depășesc scopul aplicației.

## Rezultate și verificare

Pe Mac, modelul C cuantizat a reprodus exact răspunsurile pentru 6.399 de formulări de antrenare și două loturi de câte 128 de reformulări. Ambele loturi folosesc aceleași teme și răspunsuri cunoscute. Un test separat a verificat încadrarea textului pe 254 de cadre, inclusiv meniul.

Pe placa ESP32-C3 revizia 0.4, firmware-ul de 754.304 octeți a fost verificat prin citirea digestului din flash. Detaliile testului USB sunt în [raportul de verificare](docs/verificare.md).

Pentru testul automat, închide Serial Monitor, clonează proiectul și rulează din rădăcina lui. Exemplu pentru Windows, cu Python instalat și portul real în locul lui COM5.

```powershell
py -m pip install pyserial==3.5
py check_board.py COM5
py check_board.py COM5 --all
```

Prima comandă de test verifică patru răspunsuri. A doua parcurge toate cele 128 de texte în câteva minute. Ambele verifică și lista temelor și refuzul unei întrebări despre vreme. Pe macOS sau Linux, înlocuiește `py` cu `python3` și COM5 cu portul local. Testul compară textul USB. Verificarea fizică a afișajului se face vizual.

## Compilare

Compilarea a fost verificată pe macOS cu Apple Silicon. Scriptul oferă și variante pentru macOS Intel și Linux x86-64 sau ARM64. Ai nevoie de Git, Bash, un compilator C, curl, tar, unzip, shasum și [uv](https://docs.astral.sh/uv/). Folosește o cale fără spații și rezervă aproximativ 2 GB pentru uneltele de compilare.

```sh
git clone https://github.com/sergiudanstan/llama2mcu-esp32c3.git
cd llama2mcu-esp32c3
shasum -a 256 -c model/SHA256SUMS
./build.sh
shasum -a 256 -c build/SHA256SUMS
```

Compilarea folosește [modelul antrenat](model/mecatronica.bin) inclus în proiect. Nu este necesară reantrenarea. Scriptul descarcă dependențele în `.deps/`, compilează codul de inferență, testează varianta locală și creează imaginile pentru placă. Nu scrie pe dispozitiv.

Pentru test local fără placă, rulează `./build.sh --host-only`, apoi `./build/tutor "Ce este un encoder?"`. Pe Mac poți deschide și `Mecatronica.command`.

## Instalare pe o placă nouă

**Instalarea înlocuiește bootloaderul, tabelul de partiții și aplicația.** Folosește numai o placă ESP32-C3 de 4 MB cu pinout compatibil. Tabelul conține o singură partiție pentru aplicație de 2,5 MiB la adresa 0x10000. Păstrează copia originală privată, sub un nume nou pentru fiecare dispozitiv.

Într-un terminal Bash, alege portul corect și verifică identificarea, dimensiunea memoriei și starea protecțiilor. Procedura presupune că Secure Boot și Flash Encryption sunt dezactivate.

```sh
PORT=/dev/ttyACM0
esp() { uvx --python 3.12 esptool@5.7.0 --chip esp32c3 --port "$PORT" --baud 921600 "$@"; }
esp flash-id
esp get-security-info
mkdir -p backup
esp read-flash 0 0x400000 backup/original.bin
esp verify-flash 0 backup/original.bin
```

Continuă doar după verificarea copiei și a plăcii.

```sh
esp write-flash 0x0 build/bootloader.bin 0x8000 build/partitions.bin 0x10000 build/mecatronica.bin
esp verify-flash 0x0 build/bootloader.bin 0x8000 build/partitions.bin 0x10000 build/mecatronica.bin
```

Pe o placă deja configurată, dacă `esp verify-flash 0x0 build/bootloader.bin 0x8000 build/partitions.bin` confirmă ambele imagini, este suficient să scrii și să verifici doar aplicația la 0x10000.

```sh
esp write-flash 0x10000 build/mecatronica.bin
esp verify-flash 0x10000 build/mecatronica.bin
uv run --no-project --with pyserial==3.5 python console.py "$PORT"
```

## Date și antrenare

- [corpus.py](corpus.py) construiește vocabularul, perechile de antrenare și tabelul de verificare din [lectii.txt](lectii.txt).
- [train.py](train.py) antrenează modelul pe Apple Silicon cu MLX 0.32.5 și NumPy 2.5.5. Rulează `python3 train.py` într-o copie de lucru separată. Acest pas rescrie modelul. După reantrenare, reconstruiește aplicația și repetă testele.
- [test.py](test.py) și [probe.py](probe.py) compară atât generarea directă, cât și răspunsurile filtrate cu textele așteptate.
- [display.c](display.c) controlează GC9D01 prin SPI la 20 MHz. MOSI este pe GPIO7, SCLK pe GPIO6, CS pe GPIO5, DC pe GPIO4, RST pe GPIO8 și BOOT pe GPIO9.

## Credite

Compilatorul și runtime-ul provin din [llama2mcu](https://github.com/OmarAzizi/llama2mcu/tree/86669b99692ad43fcf996edd4e6191b8629c9e10). Vezi [notificările proiectului original](https://github.com/OmarAzizi/llama2mcu/blob/86669b99692ad43fcf996edd4e6191b8629c9e10/THIRD_PARTY_NOTICES.md). Compilarea folosește Espressif GCC 14.2.0 și bibliotecile ESP-IDF 5.5.4 din Arduino-ESP32 3.3.8. Glifele provin din [DejaVu Sans](LICENSE_DEJAVU).
