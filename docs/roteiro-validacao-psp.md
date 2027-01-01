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
| Data, responsável e revisão | 2027-01-01 · sessão local · commit `49aa618` / `78b7b3d` |
| Modelo, firmware/CFW e armazenamento | PSP Street / E1000 (`model=8`), FW `6.60` (`devkit=0x06060010`), ARK-4 (`PLUGINS.TXT`), `ms0:/` |
| Build PSPSDK e opções relevantes | `pspdev/pspdev:latest`, `prxshot.prx` 20370 B (zero warnings, zero símbolos indefinidos); `vsh`, `game`, `pops`; `ScreenshotKey = 0x000101` (`L + SELECT`), `XMBClearCache = 0` |
| VSH | Não evidenciado em disco (nenhum diretório `XMB` em `D:\PSP\SCREENSHOT\` ou `D:\PICTURE\`) |
| Jogo e identificação | **PASS** — `ULJM05479` (*Yu-Gi-Oh! 5D's Tag Force 4*): `pic_0000.bmp` a `pic_0003.bmp` (4× `480×272×24`, 391734 B, 127–685 cores únicas amostradas) + `PSCM.DAT` válido (27662 B, `ICON0.PNG` válido, 3 pares SFO) |
| Homebrew e comparação com diretório anterior | **PASS** (`ShadowGBA` → `PSA8F0650C`, ID idêntico ao previsto no host): `pic_0000.bmp` (`480×272×24`, 391734 B, 198 cores amostradas) + `PSCM.DAT` válido (13631 B, `ICON0.PNG` válido, `TITLE='ShadowGBA\0'`). `s9xTYLcm_mod` não foi capturado em disco (validado no host em `ERR-002`) |
| POPS (PS1) | **PASS** (`SLUS01476` / *Capcom vs. SNK - Millennium Fight 2000 Pro* → `PS9450B3D2`, ID idêntico ao previsto no host): `pic_0000.bmp` (`480×272×24`, 391734 B, 363 cores amostradas) + `PSCM.DAT` válido (16400 B, `ICON0.PNG` válido, 3 pares SFO) |
| Configuração e recuperação de falha | `ScreenshotKey = 0x000101` funcionou em hardware; nenhum `D:\prxshot.log` gerado. Ensaio destrutivo de `ScreenshotName` inválido e falha de armazenamento no PSP não executados (cobertos por testes host) |
| Evidências, limitações e eventuais bloqueios | Todos os 6 BMPs e 3 `PSCM.DAT` validados por inspeção direta em `D:\PSP\SCREENSHOT\`. Sem captura `XMB` (VSH) nem `s9xTYLcm_mod` no cartão; sem comparação contra diretórios históricos anteriores (pasta não existia antes) |
