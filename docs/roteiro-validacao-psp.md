# Roteiro de validação no PSP

## Preparação

- Compilar `prxshot.prx` com o PSPSDK e registrar a revisão do Git e a versão da ferramenta.
- Instalar o plugin e os arquivos necessários conforme `readme.txt`; habilitá-lo em VSH e jogo.
- Registrar modelo do PSP, firmware/CFW, tipo de armazenamento e opções alteradas de `prxshot.ini`.
- Reservar espaço para as capturas e manter cópia das imagens anteriores.

## Cenários

Em cada cenário, pressionar a combinação configurada, verificar que o sistema continua responsivo e abrir o BMP no PSP ou em um computador. Registrar caminho, dimensões 480 × 272, orientação, cores e resultado. Repetir a captura e verificar que o arquivo anterior permanece intacto.

1. **VSH:** capturar a tela do menu, verificar diretório XMB e, quando aplicável, sua apresentação no visualizador de imagens.
2. **Jogo:** capturar um jogo em execução, verificar diretório do jogo e o retorno ao jogo após a captura.
3. **Homebrew:** capturar um homebrew em execução e verificar o diretório; quando houver uma instalação anterior, comparar o identificador com o diretório histórico sem apagar nenhuma imagem.
4. **Configuração:** repetir com um `ScreenshotName` válido e outro inválido; verificar o uso do padrão para o inválido. Restaurar a configuração original após o ensaio.
5. **Falha de armazenamento:** em ambiente de teste controlado, tornar o destino indisponível e tentar uma captura; restaurar o acesso e testar novamente. Registrar arquivos parciais e erros observados sem concluir que a remoção é garantida quando o armazenamento a recusa.

## Registro

| Campo | Resultado |
| --- | --- |
| Data, responsável e revisão | Pendente |
| Modelo, firmware/CFW e armazenamento | Pendente |
| Build PSPSDK e opções relevantes | Pendente |
| VSH | Pendente |
| Jogo e identificação | Pendente |
| Homebrew e comparação com diretório anterior | Pendente |
| Configuração e recuperação de falha | Pendente |
| Evidências, limitações e eventuais bloqueios | Pendente |

Sem um PSP disponível, registrar **bloqueado por ausência de dispositivo**; a compilação e os testes locais não substituem esta validação.
