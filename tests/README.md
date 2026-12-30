# Testes locais

Os testes compilam código de produção com stubs das funções PSP e não exigem dispositivo. Instale Python 3, GCC compatível com C99 e GNU Make; na raiz execute `make -f tests/Makefile test`. No Windows com MinGW, use `mingw32-make -f tests/Makefile test`. Para executar todos os testes com AddressSanitizer e UndefinedBehaviorSanitizer em Linux, instale as bibliotecas correspondentes ao GCC e execute `make -f tests/Makefile sanitize`. O build com PSPSDK e o teste em PSP continuam necessários.
