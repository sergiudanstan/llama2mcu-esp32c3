# Verificarea tutorelui de mecatronică

## Teste pe placa fizică

Waveshare ESP32-C3-LCD-0.71, ESP32-C3 revizia 0.4, flash 4 MB, USB Serial/JTAG. Am verificat bootloaderul, tabelul de partiții și aplicația existentă înainte de scriere. Am înlocuit numai aplicația la adresa 0x10000. După scriere, `esptool 5.7.0 verify-flash` a confirmat toate cele trei imagini. Compilarea din acest proiect pe Mac a produs fișiere identice, octet cu octet.

| Imagine | Octeți | SHA-256 |
| --- | ---: | --- |
| Bootloader | 18.672 | `ffc1a25bb4f06e8e3f9edb34a3cc3559b142f34537835f5c2aa76cba0f4d9482` |
| Tabel de partiții | 3.072 | `f7ce949562133bc35006f448ddbbdb91d1910d06c7bf959668c9004e11cffa48` |
| Mecatronică | 754.304 | `dc1429569a19d7c7c6a46b16bb55278ba837b6f2c5fa136c2b9225e2401c5b30` |

Testul scurt prin USB a confirmat meniul, toate cele 64 de titluri, refuzul unei întrebări despre vreme și patru răspunsuri complete.

| Întrebare | Timp până la revenirea promptului |
| --- | ---: |
| Ce este un encoder? | 1,64 s |
| Dă-mi un exemplu de PWM. | 2,69 s |
| Ce este cinematica inversă? | 1,97 s |
| Cum funcționează un regulator PID? | 2,23 s |

Timpii includ transferul USB și pauza de 0,5 s pentru afișarea întrebării. Fiecare răspuns a fost comparat cu textul din [lectii.txt](../lectii.txt).

**Testul extins pe placă este parțial.** Primele 67 de răspunsuri au corespuns exact. Conexiunea USB s-a întrerupt înainte de primirea răspunsului 68. Mediana pentru cele 67 de răspunsuri a fost de 1,89 s. Celelalte 61 de răspunsuri din acest test și butonul BOOT nu au fost verificate pe această versiune. Aspectul fizic al ecranului este documentat numai prin [fotografiile](../README.ro.md#fotografii-de-pe-placă) răspunsurilor despre encoder și senzor.

## Teste locale

Pe Mac, modelul cuantizat și codul de inferență C au produs exact textele așteptate pentru cele 6.399 de formulări de antrenare și două loturi de câte 128 de reformulări. Am testat atât generarea directă, cât și varianta cu verificarea răspunsului. Cele două loturi se referă la aceleași 128 de texte, deci nu măsoară capacitatea de a rezolva probleme noi.

Testul de afișare a verificat pe calculator lățimea liniilor, încadrarea în cerc și numărul de caractere pe 254 de cadre. Un test cu limită de doi pixeli a declanșat eroarea așteptată. Comparatorul USB a respins un răspuns greșit introdus deliberat.

Pentru repetare, vezi [instrucțiunile de test](../README.ro.md#test-pe-alt-pc).
