#!/bin/bash
[ -f bilans.txt ] || echo 1000 > bilans.txt

while true; do
  bilans=$(cat bilans.txt)
  clear
  cat <<'EOF'
   ____    _    ____ ___ _   _   ___
  / ___|  / \  / ___|_ _| \ | | / _ \
 | |     / _ \ \___ \| ||  \| || | | |
 | |___ / ___ \ ___) | || |\  || |_| |
  \____/_/   \_\____/___|_| \_| \___/


EOF
  printf '   Bilans: $%s\n\n' "$bilans"
  cat <<'EOF'
   +----------------------------+
   |  1)  Blackjack             |
   |  2)  Ruletka               |
   |  3)  Orzel i reszka        |
   |  4)  Plinko                |
   |  0)  Quit                  |
   +----------------------------+
EOF
  read -r -p "   Wybierz gre: " choice
  case $choice in
    1) echo "Blackjack coming soon..."; sleep 2 ;;
    2) echo "Roulette coming soon...";  sleep 2 ;;
    3) ./szablon ;;
    4) ./plinko ;;
    0) echo "Thanks for playing!"; exit 0 ;;
    *) echo "Invalid choice."; sleep 2 ;;
  esac
done
