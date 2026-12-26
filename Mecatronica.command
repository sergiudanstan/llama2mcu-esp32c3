#!/bin/zsh
cd "${0:A:h}" || exit 1
export LC_CTYPE=UTF-8
if [[ ! -x ./build/tutor ]]; then
    ./build.sh --host-only || exit 1
fi
echo 'Mecatronică  •  64 de teme  •  Model local'
echo 'Ce este un encoder?  /  Dă-mi un exemplu de PWM'
echo 'Scrie :teme pentru listă sau :stop pentru ieșire.'
echo
topics=("${(@s:|:)$(./build/tutor <<< ':teme')}")
while true; do
    printf "Întrebare › "
    IFS= read -r line || break
    case "$line" in
        :stop|:q) break ;;
        :teme)
            for ((i=1;i<=${#topics};i++)); do
                printf "%2d. %-28s" "$i" "${topics[i]}"
                if ((i%2==0)); then echo; fi
            done
            echo "Scrie numărul unei teme pentru definiție sau E și numărul pentru un exemplu."
            ;;
        '') continue ;;
        *)
            if [[ "$line" =~ '^([eE]?)([0-9]{1,2})$' ]]; then
                num=$match[2]
                if (( num>=1 && num<=${#topics} )); then
                    if [[ -n "$match[1]" ]]; then line="Exemplu de ${topics[num]}"; else line="Ce este ${topics[num]}"; fi
                fi
            fi
            ./build/tutor "$line"
            ;;
    esac
    echo
done
