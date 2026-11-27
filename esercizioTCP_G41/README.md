# Esonero Reti di Calcolatori 2026–27 · Gruppo G41

Prima assegnazione di laboratorio sulle socket TCP. Sistema operativo usato per la prova: Windows.

## Compilazione
Su Windows, con GCC (MinGW-w64):

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic serverTCP_G41/server.c -o server.exe -lws2_32
gcc -std=c11 -Wall -Wextra -Wpedantic clientTCP_G41/client.c -o client.exe -lws2_32
```

### Esempio di sessione

Client:

```
Connesso con il server il cui nome IP: 127.0.0.1
connessione avvenuta
Inserisci tre interi n1 n2 n3: 10 20 5
Risultato: 25
Inserisci tre interi n1 n2 n3: 90 20 10
QUIT
```

Server:

```
Server in ascolto sulla porta 27015...
Connesso con il client il cui nome IP: 127.0.0.1
la somma di 10+20-5=25
la somma di 90+20-10=100
Inviato QUIT, chiusura connessione col client.
```