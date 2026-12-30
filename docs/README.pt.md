# CardPilot

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [Italiano](README.it.md) | [Français](README.fr.md) | **Português**

![banner](images/banner.png)

Transforme um **M5Stack Cardputer Adv** em um teclado + mouse de bolso para qualquer
computador, celular ou tablet — via **Bluetooth LE** ou **USB-C**.

- ⌨️ **Teclado** — todas as 56 teclas enviam keycodes HID padrão (funciona até na BIOS via USB)
- 🖱️ **Mouse por inclinação** — incline o dispositivo para mover o cursor, usando o
  acelerômetro embutido (cursor por setas como alternativa)
- 📶 **3 slots Bluetooth** — mantenha o pareamento com até 3 dispositivos e alterne entre eles
- ⚙️ **Menu de configurações no próprio dispositivo** — configurações salvas no cartão TF
- Funciona com Windows / macOS / Linux / Android / iPadOS / iOS

![work1](images/1.jpeg)
![work2](images/2.jpeg)

## Início rápido

1. **Grave o firmware** — veja [Gravação](#gravação).
2. **Bluetooth (padrão):** pareie `CardPilot` nas configurações
   Bluetooth do seu dispositivo. Não precisa de PIN.
3. **Prefere USB?** Segure **BtnA** por ~0,7 s para abrir o menu, escolha
   *Transport → USB* (o dispositivo reinicia) e conecte um cabo USB-C de **dados**.
4. Pronto para digitar. Pressione **Fn+Espaço** para trocar o modo de entrada:
   **Teclado → Mouse → Teclado+Mouse**.

A barra de status superior mostra: estado da conexão (`OK` / `ADV`), modo de entrada
(`[KEY]` / `[MOUSE]` / `[K+M]`), `CAPS`, sensibilidade de inclinação `S1–S5` e bateria.

## Modos de entrada

| Modo | Teclado | Cursor |
| :-- | :-- | :-- |
| **Teclado** | todas as teclas digitam | desligado |
| **Mouse** | as teclas viram controles do mouse | incline para mover — **segure qualquer tecla para mover** (embreagem) |
| **Teclado+Mouse** *(padrão)* | todas as teclas digitam | inclinação sempre ativa, pausada enquanto digita |

### Teclas no modo Mouse

Dispostas como setas em `; , . /`:

| Tecla | Ação |
| :-- | :-- |
| `,` / **Enter** / **BtnA** | botão esquerdo |
| `/` | botão direito |
| `m` | botão do meio |
| `;` / `.` | roda para cima / para baixo |
| qualquer outra tecla (segurar) | embreagem — o cursor só se move enquanto pressionada |

### Extras do modo Teclado+Mouse

| Tecla | Ação |
| :-- | :-- |
| **BtnA** toque curto | clique esquerdo |
| `Opt` + `,` / `/` / `m` | botão esquerdo / direito / do meio |
| `Opt` + `;` / `.` | roda para cima / para baixo |
| `Opt` toque rápido | um toque da tecla GUI/Win/Cmd |

> Enquanto pressionada, `Opt` atua como prefixo local do mouse e **não** é enviada
> ao host. Para combinações com a tecla GUI (ex.: Win+C), use o modo **Teclado**,
> onde `Opt` é um modificador GUI normal.

### Cursor por setas

Usado quando você define *Cursor source = arrows* no menu, ou automaticamente se o
sensor de movimento falhar. Apenas no modo Mouse:

| Tecla | Ação |
| :-- | :-- |
| `;` `,` `.` `/` | mover para cima / esquerda / baixo / direita (acelera enquanto pressionada) |
| `j` / `k` | botão esquerdo / direito |
| `u` / `n` | roda para cima / para baixo |
| **Enter** / **BtnA** | botão esquerdo |

## Camada Fn

Modificadores: `Ctrl`, `Shift` (Aa), `Alt`, `Opt` = GUI/Win/Cmd. `Fn` é local e
nunca é enviada ao host.

| Tecla | Camada Fn | | Tecla | Camada Fn |
| :-- | :-- | :-- | :-- | :-- |
| `` ` `` | Esc | | `u` | PgUp |
| `1` … `9`, `0` | F1 … F9, F10 | | `i` | Insert |
| `-` / `=` | F11 / F12 | | `p` | PrintScreen |
| Backspace | Delete | | `a` | CapsLock |
| `e` | End | | `d` | PgDn |
| `h` | Home | | `;` | ↑ |
| `,` / `.` / `/` | ← / ↓ / → | | Espaço | trocar modo de entrada |

Todo o resto digita o símbolo impresso (layout US; vale o layout do host).

## Menu de configurações

Segure **BtnA** por ~0,7 s para abrir/fechar (a entrada para o host fica pausada
enquanto aberto). Navegue com `;` para cima, `.` para baixo, **Enter** seleciona,
`` ` `` / **Backspace** volta.

| Item | O que faz |
| :-- | :-- |
| **Conexão** | BLE / USB (salva e reinicia) |
| **Idioma** | Enter alterna o idioma e salva a escolha. O teclado mantém o layout americano. |
| **Perfil BLE** | Pressione Enter para alternar entre os perfis 1 → 2 → 3 → 1. Cada um tem sua própria identidade Bluetooth. Em USB, a seleção vale para a próxima sessão BLE. |
| **Apagar pares** (BLE) | remove os vínculos dos **3 slots** — remova também o dispositivo nos hosts |
| **Controle IR** | Controle um aparelho ou navegue por `/infrared/` no cartão TF |
| **Ditado Fn+V** | Escolha o atalho de ditado |
| **Microfone USB** | Segure Fn+V para falar |
| **Sensibilidade** | velocidade do cursor por inclinação, 1–5 |
| **Embreagem** | padrão / segurar-para-mover / segurar-para-congelar / sempre ativo |
| **Fonte do cursor** | inclinação / teclas de seta |
| **Recalibrar** | mantenha imóvel sua pose neutra preferida por ~1 s |
| **Brilho** | brilho da tela, 20-100% em passos de 20% (padrão 80%) |
| **Orientação** | Em Auto (padrão), vire o aparelho de cabeça para baixo e segure por 0,4 s para girar a tela em 180°. Na horizontal ou de lado, a tela mantém a orientação. Normal e Invertido fixam a orientação. |
| **Nome do aparelho** | alterna entre nomes predefinidos (texto livre: edite o arquivo de configurações) |
| **Sobre** | versão + backend de configurações |

As configurações ficam em **`/kbmouse/settings.txt`** no cartão TF (formato
`key=value` simples, seguro para editar à mão), com fallback para a flash interna
quando não há cartão.

Após a atualização, o nome Bluetooth padrão passa a ser `CardPilot`. Os nomes personalizados são mantidos.

Padrão `language=en`. Outros valores `zh-CN`, `zh-TW`, `fr`, `it`, `pt`.

## Controle IR

Segure **BtnA** e escolha **Controle IR**. A lista mostra o total de arquivos internos. Use `;` e `.` para escolher a biblioteca, o cartão TF ou um dos dez perfis. Use `,` e `/` para mudar de página e **Enter** para abrir. Selecione o comando com `;` e `.`. Aponte para o receptor e pressione **Enter** para enviar ou **1–9** para enviar diretamente o comando numerado. **Backspace** volta à tela anterior. **Tab** abre os [arquivos `.ir`](../README.md#infrared-remote) do cartão TF. A compatibilidade varia conforme o modelo. O emissor funciona sem computador e não aprende códigos.

Pressione **B** para abrir a biblioteca interna e digite para filtrar a pasta. **F** salva um arquivo interno como favorito e o recupera na tela de perfis. Curated inclui 2.013 arquivos de origem e Standard inclui 8.859. Confira o espaço no M5Launcher e use `-app.bin`. Faça backup antes de instalar a imagem completa Standard com uma única partição de aplicativo.

**Ditado Fn+V** vem desativado. Selecione Windows (Win+H), Mac/Custom (Ctrl+Shift+D configurado manualmente) ou ChromeOS (Launcher+D). No modo teclado ou combinado, **Fn+V** inicia o ditado no dispositivo conectado, usando o microfone dele.

No modo **Auto**, o dispositivo tenta identificar Windows, Mac ou Android via USB. O Linux pode aparecer como Android. Confira a parte inferior da tela. Com `?`, nenhum atalho é enviado. **Fn+C** seleciona o sistema para a sessão USB ou salva a escolha no perfil Bluetooth atual.

O perfil Android envia a tecla de ditado (Android 16 e método de entrada compatível). Para usar o microfone do Cardputer, ative **Microfone USB** e confirme a reinicialização no modo USB. Selecione essa entrada no dispositivo, segure **Fn+V** e fale quando aparecer **MIC USB**. Solte para parar a captura. Você também pode desativar o atalho e iniciar o ditado manualmente. Via Bluetooth, apenas o atalho é enviado.

## Gravação

### Imagens pré-compiladas

O envio de uma tag `vX.Y.Z` inicia os testes nativos e a compilação. Se ambos passarem, as quatro imagens serão publicadas em [Releases](https://github.com/FelixJI/CardPilot/releases). O rodapé dos ajustes e a tela Sobre exibem a versão e a edição. Em um repositório Git, `make release` mostra `dev-<revisão>`. Para compilar localmente, ative um ambiente virtual Python 3.13 e instale o GNU Make e um compilador C++17.

```bash
python -m pip install -r requirements-build.txt
make test
make release
```

compila as quatro imagens de distribuição em `release/`:

| Arquivo | Como gravar |
| :-- | :-- |
| `CardPilot-curated-full.bin` | gravar no offset **0x0** com esptool / M5Burner |
| `CardPilot-standard-full.bin` | gravar no offset **0x0** com esptool / M5Burner |
| `CardPilot-curated-app.bin` | copiar para o cartão TF e instalar pelo [M5Launcher](https://bmorcelli.github.io/Launcher/) |
| `CardPilot-standard-app.bin` | copiar para o cartão TF e instalar pelo [M5Launcher](https://bmorcelli.github.io/Launcher/) |

```bash
esptool --chip esp32s3 write-flash 0x0 release/CardPilot-curated-full.bin
```

### Compilar do código-fonte (PlatformIO)

```bash
pio run -e cardputer-adv            # build
pio run -e cardputer-adv-standard   # Standard
pio run -e cardputer-adv -t upload  # flash over USB
pio test -e native                  # unit tests (no hardware needed)
```

Se a porta USB não aparecer (primeira gravação / firmware corrompido), entre no
modo de download: desligue → segure **G0/BtnA** → conecte o USB → solte.

**Notas sobre o M5Launcher:** as configurações ficam no cartão TF, então sobrevivem
à troca de firmwares; os pareamentos BLE podem se perder na troca — pareie de novo
depois. Este firmware nunca toca no **G5** e nunca apaga a NVS inteira.

## Dicas e solução de problemas

- **A tela desliga após 20 s de inatividade** para economizar bateria — qualquer tecla,
  clique ou inclinação a religa na hora. A entrada continua funcionando com a tela desligada.
- **Mantenha o dispositivo imóvel por ~1 s ao ligar** — ele captura a pose neutra
  (a tela mostra *CALIBRATING*). Sempre que o movimento do cursor é ativado, a pose
  daquele momento vira o novo centro, então o cursor nunca deriva sozinho.
- **Ponteiro do mouse no iPhone/iPad:** ative
  **Ajustes → Acessibilidade → Toque → AssistiveTouch**. O teclado funciona
  direto, sem configuração.
- **O Bluetooth parou de funcionar depois de parear de novo?** Remova o dispositivo
  da lista Bluetooth do host, use *Clear pairing* no menu e pareie novamente.
- **Sensor de movimento não detectado?** O firmware muda automaticamente para o
  cursor por setas e avisa na tela.
- **Direção da inclinação invertida no seu hardware?** Ajuste `rollSign` /
  `pitchSign` em `src/core/mouse_engine.h`.
- **Regravar sempre funciona:** a porta USB continua sendo um console serial nos
  dois transportes — sem malabarismo com o botão de boot. No transporte USB o
  dispositivo é um composto `CDC + HID keyboard + HID mouse` e digita na BIOS/UEFI.

## Agradecimentos

O CardPilot é baseado no projeto [Cardputer-Keyboard-Mouse](https://github.com/jayden-sudo/Cardputer-Keyboard-Mouse) de Jayden, publicado sob a [licença MIT](../LICENSE). FelixJI mantém esta versão.
