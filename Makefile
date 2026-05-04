all:
	@echo " "
	@echo "Available make targets: "
	@echo "IRIX6: make sginet-light-irix6"
	@echo "IRIX5: make sginet-light-irix5"
	@echo "IRIX4: make sginet-light-irix4"
	@echo " "

sginet-light-irix4:
	cc sginet-light.c -DIRIX4 -o sginet-light

sginet-light-irix5:
	cc sginet-light.c -DIRIX5 -o sginet-light

sginet-light-irix6:
	cc sginet-light.c -DIRIX6 -o sginet-light

clean:
	rm -f *.o sginet-light
