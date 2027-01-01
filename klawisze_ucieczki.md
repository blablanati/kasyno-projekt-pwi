# Klawisze ucieczki (ANSI escape codes)

Każda sekwencja zaczyna się od `\033[` (ESC + `[`). Poniżej podany jest tylko ciąg po tym prefiksie.

Przykład: `\033[2J` → wyczyść ekran, `\033[31m` → czerwony tekst.

## Kursor

| Kod | Opis |
|---|---|
| `\033[r;cH` | move cursor to `<r,c>` |
| `\033[nA` | move n rows up |
| `\033[nB` | move n rows down |
| `\033[nC` | move n columns right |
| `\033[nD` | move n columns left |
| `\033[nE` | move n rows down and jump to start (~`n*\n`) |
| `\033[nF` | move n rows up and jump to start |

## Czyszczenie ekranu

| Kod | Opis |
|---|---|
| `\033[0J` | clear from cursor to end of screen (everything past) |
| `\033[1J` | clear from cursor to start of screen (everything before) |
| `\033[2J` | clear everything on screen (flickers!!) |
| `\033[3J` | clear everything on screen plus scrollback |

## Czyszczenie linii

| Kod | Opis |
|---|---|
| `\033[0K` | clear from cursor to end of line (cut off after) |
| `\033[1K` | clear from cursor to start of line (cut off before) |
| `\033[2K` | clear the entire line (does not move cursor!!) |

## Widoczność kursora

| Kod | Opis |
|---|---|
| `\033[?25l` | hide cursor |
| `\033[?25h` | show cursor |

## Alternatywny ekran

| Kod | Opis |
|---|---|
| `\033[?1049h` | open clean screen (~vim) |
| `\033[?1049l` | close opened screen (goes back to the terminal) |

## Kolory i styl: `\033[<n>m`

### Styl

| Kod | Opis |
|---|---|
| `\033[0m` | reset |
| `\033[1m` | bold |
| `\033[2m` | dim |
| `\033[3m` | italic |
| `\033[4m` | underline |
| `\033[7m` | invert fg/bg |

### Kolory tekstu (fg)

| Kod | Kolor |
|---|---|
| `\033[30m` | black |
| `\033[31m` | red |
| `\033[32m` | green |
| `\033[33m` | yellow |
| `\033[34m` | blue |
| `\033[35m` | magenta |
| `\033[36m` | cyan |
| `\033[37m` | white |

### Kolory tła (bg)

bg = fg + 10, czyli `40`–`47` (np. `\033[41m` → czerwone tło).
