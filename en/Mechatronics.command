#!/bin/zsh
cd "${0:A:h}" || exit 1
export LC_CTYPE=UTF-8
if [[ ! -x ./build/tutor ]]; then
    ../build.sh --english --host-only || exit 1
fi
echo 'Mechatronics  •  64 topics  •  Local model'
echo 'Ask "What is an encoder?" or "Give me an example of PWM."'
echo 'Use :topics for the list and :quit to exit.'
topics=("${(@s:|:)$(./build/tutor <<< ':topics')}")
while true; do
    printf "\nQuestion › "
    IFS= read -r line || break
    case "$line" in
        :quit|:q) break ;;
        :topics)
            for ((i=1;i<=${#topics};i++)); do
                printf "%2d. %-28s" "$i" "${topics[i]}"
                if ((i%2==0)); then echo; fi
            done
            echo "Enter a number for a definition or E and the number for an example."
            ;;
        '') continue ;;
        *)
            if [[ "$line" =~ '^([eE]?)([0-9]{1,2})$' ]]; then
                num=$match[2]
                if (( num>=1 && num<=${#topics} )); then
                    if [[ -n "$match[1]" ]]; then line="Example of ${topics[num]}"; else line="Define ${topics[num]}"; fi
                fi
            fi
            ./build/tutor "$line"
            ;;
    esac
done
