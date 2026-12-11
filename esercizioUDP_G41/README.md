# Esonero Reti di Calcolatori 2026–27 · Gruppo G41

Seconda assegnazione di laboratorio sulle socket UDP. Sistema operativo usato per la prova: Windows.

## Compilazione
Su Windows, con GCC (MinGW-w64):

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic serverUDP_G41/server.c -o server.exe -lws2_32
gcc -std=c11 -Wall -Wextra -Wpedantic clientUDP_G41/client.c -o client.exe -lws2_32
```

### Esempio di sessione

Client:

```
Nome host del server: 127.0.0.1
Porta del server: 48000
OK
Stringa alfanumerica (invio a vuoto per uscire): ciao123
Vocali maiuscole ricevute: I A O
Stringa alfanumerica (invio a vuoto per uscire): Reti2026
Vocali maiuscole ricevute: E I
Stringa alfanumerica (invio a vuoto per uscire):
```

Server:

```
Server in ascolto sulla porta 48000...
MSG "Hello" ricevuto dal client con nomehost: nomepc
```