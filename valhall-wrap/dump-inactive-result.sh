for ((i = 0 ; i < 16 ; i++)); do
	cp template.asm tmp.asm
	sed -i -e "s/VALUE/$i/" tmp.asm
	./computerator.sh tmp.asm 2>/dev/null | tail -n 64 | head -n 1
done
