<a id="using-filespacer"></a>

# Utilizar o FileSpacer

O FileSpacer memoriza a posição e o aspeto de cada janela entre aberturas. As pastas voltam ao seu lugar e tornam-se reconhecíveis, como objetos dispostos numa secretária. Oferece também atalhos configuráveis, ações rápidas e uma interface simples e personalizável.

<a id="window-navigation-and-layout"></a>

## Navegação e disposição das janelas

<div id="navegação-entre-janelas"></div>
<div id="window-navigation"></div>
<div id="posicionamento-das-janelas"></div>
<div id="window-placement"></div>
<div id="gestão-das-janelas"></div>
<div id="managing-windows"></div>

**Cada pasta tem a sua própria janela.** Se já estiver aberta, o FileSpacer traz a janela para primeiro plano. A posição, o tamanho, a apresentação, a disposição dos ícones e a posição de deslocamento são memorizados, mesmo depois de mover ou mudar o nome da pasta. As janelas sem posição guardada são colocadas de forma a limitar a sobreposição (opção em **Definições > Janelas**).

<div id="bloqueio-do-estado-guardado"></div>
<div id="locking-a-saved-layout"></div>

**É possível bloquear a posição, o tamanho e a apresentação atuais de uma pasta para os recuperar em cada abertura.** As alterações posteriores são temporárias. As posições dos ícones continuam a ser guardadas. É possível **repor a disposição bloqueada** sem fechar a janela.

**Desbloquear o estado da janela** mantém a disposição atual e permite voltar a guardar as alterações.

O bloqueio ativa-se em **Definições > Janelas**. Também é possível personalizar a apresentação do cadeado à esquerda da barra de título e ativar o clique nesse ícone para bloquear ou desbloquear o estado da janela. Também é possível [adicionar este comando ao menu da barra de título](#customize-the-title-bar-menu). Desativar a função elimina todos os bloqueios e oculta o ícone.

<img src="images/locked-title.png" alt="Pormenor do título da pasta com o indicador de cadeado." width="280">

Abrir uma pasta ou a pasta superior fecha a janela de origem por predefinição. **Manter Ctrl premido durante a abertura** faz o contrário, seja qual for a forma de abrir. Este comportamento configura-se em **Definições > Janelas**. Abrir várias pastas selecionadas mantém a janela de origem aberta.

O menu junto ao título permite alternar entre pastas abertas e fechar as janelas das pastas superiores. **Ctrl+Shift+T** reabre a última pasta fechada com a sua disposição e seleção. A lista de atalhos da barra de tarefas também inclui pastas fechadas recentemente e afixadas no Acesso rápido.

<div id="grupos-de-pastas"></div>

| Atalho | Ação |
| --- | --- |
| Ctrl+N | Abrir a pasta inicial escolhida nas definições ou ativar a sua janela existente, mantendo aberta a janela de origem. |
| Ctrl+W | Fechar a janela, incluindo a partir dos campos de endereço ou pesquisa. |
| Retrocesso | Abrir a pasta superior, respeitando a definição para manter aberta a janela de origem. |
| Ctrl+Retrocesso | Abrir ou ativar a pasta superior, invertendo a definição para manter aberta a janela de origem. |
| F4, Ctrl+L ou Alt+D | Selecionar o endereço. |
| F3, Ctrl+E ou Ctrl+F | Colocar o foco na pesquisa. |
| F5 ou Ctrl+R | Atualizar a pasta, mesmo durante a escrita no endereço ou na pesquisa. |

Nos campos de endereço, pesquisa e mudança de nome, Retrocesso e Ctrl+Retrocesso mantêm a sua função de edição de texto. Os ficheiros de texto continuam a poder ser criados no menu de contexto **Novo**.

<div id="folder-groups"></div>

**Guardar / abrir um grupo de pastas**, no menu do título, permite recuperar várias pastas em conjunto com as respetivas disposições guardadas.

<div id="drag-and-browse"></div>

**Percorrer pastas ao arrastar.** Ao arrastar a partir de uma janela do FileSpacer com o botão esquerdo, parar sobre uma pasta abre-a temporariamente sem fechar a janela de origem. É possível continuar pelas subpastas ou regressar a uma janela anterior e largar no fundo ou sobre o ícone de uma pasta. Para largar sobre um ícone, não é preciso esperar que a pasta abra. **Ctrl** copia e **Shift** move os ficheiros. **Esc** cancela.

As janelas que já estavam abertas mantêm-se abertas. Das abertas durante o gesto, por predefinição só fica a de destino. Entrar numa subpasta e depois voltar para largar na pasta superior mantém esta aberta e fecha a subpasta. Em **Definições > Janelas**, pode escolher-se o tempo de espera (um segundo por predefinição) ou desativar **Manter a pasta de destino aberta ao soltar** para fechar todas as janelas abertas durante o gesto.

![Percorrer uma subpasta ao arrastar e voltar à pasta superior para largar o ficheiro.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Apresentação do conteúdo das pastas

O FileSpacer estende a personalização de ícones de pastas do Windows às partilhas de rede. Na vista de um servidor como `\\servidor`, cada partilha apresenta o ícone indicado no seu ficheiro `desktop.ini` por `IconResource` ou por `IconFile` e `IconIndex`. Consulte [a documentação da Microsoft sobre a personalização de ícones de pastas](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

<div id="apresentação-e-disposição"></div>

**Ctrl+roda do rato** percorre os tamanhos dos ícones e os modos de vista. O gesto de zoom do painel tátil usa a mesma ação quando o Windows o encaminha. **Ctrl+Shift+1 a 8** seleciona, por ordem, ícones extra grandes, grandes, médios e pequenos, lista, detalhes, mosaicos e conteúdo. O modo é memorizado para a pasta; o bloqueio do estado guardado mantém o comportamento habitual.

<div id="view-and-layout"></div>
<div id="disposição-dos-ícones"></div>
<div id="icon-layout"></div>

Em **Ver > Disposição**, escolher como dispor os ícones:

- **Automática** dispõe os ícones sem espaços vazios.
- **Na grelha** permite escolher posições na grelha e deixar espaços vazios.
- **Livre** permite colocá-los em qualquer posição, como no ambiente de trabalho do Windows.

Estas opções estão disponíveis em todos os tamanhos de ícones. **Lista**, **Detalhes** e **Conteúdo** mantêm a disposição ordenada.

**Realinhar os ícones** ajusta a disposição atual à grelha do Windows uma única vez, sem mudar o modo de disposição nem preencher os espaços vazios.

No modo **Livre**, manter **S** premida durante o arrasto e até soltar o botão do rato para alinhar na grelha apenas os ícones arrastados. Os restantes ficam no mesmo lugar. Soltar **S** antes de largar os ícones mantém a disposição livre. Na vista de ícones, uma moldura cinzenta indica a posição de destino.

**Espaçamento horizontal dos ícones** e **Espaçamento vertical dos ícones**, no menu **Ver**, permitem ajustar a distância entre os ícones de cada pasta de forma independente. Aplicam-se a todos os tamanhos de ícones, mas não às vistas **Lista**, **Detalhes**, **Mosaicos** ou **Conteúdo**. Ativam-se em **Definições > Ficheiros**, com **Permitir ajustar o espaçamento por pasta**. No posicionamento **Livre**, os ícones já colocados mantêm a posição.

Arrastar o controlo deslizante para ajustar o espaçamento. **100%** corresponde ao espaçamento habitual do Windows. As definições também permitem reposicionar os ícones ao arrastar o controlo e repor o espaçamento de todas as pastas.

<div id="details-columns"></div>

Na vista **Detalhes**, as colunas podem ajustar-se automaticamente a toda a largura da janela. A função é permitida em **Definições > Ficheiros** e ativada ou desativada para cada pasta no respetivo menu **Ver**.

![Colunas da vista Detalhes a ocupar toda a largura e alargamento manual da coluna Nome.](images/details-columns.gif)

A **atualização contínua**, também disponível nas definições, pode tornar o redimensionamento menos fluido. Por prudência, é desaconselhada com mais de algumas dezenas de ficheiros.

<div id="opções-de-apresentação"></div>
<div id="view-options"></div>

Por predefinição, as pastas são agrupadas antes dos ficheiros, como no Explorador de Ficheiros. **Misturar pastas e ficheiros na ordenação**, em **Definições > Ficheiros**, ordena ambos em conjunto, como no [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) e no [Linux](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). A opção aplica-se a Detalhes, Lista e ícones organizados automaticamente. As pastas virtuais e os arquivos mantêm a ordenação do Windows.

![Pastas e ficheiros na mesma ordem alfabética.](images/mixed-sorting.png)

Nas mesmas definições, **Mostrar o nome completo do ficheiro selecionado** permite ler o nome inteiro na vista de ícones, mesmo que seja muito comprido. Aplica-se quando está selecionado um único ficheiro.

![Um nome de ficheiro comprido, selecionado e apresentado na íntegra na vista de ícones.](images/selected-name.png)

<div id="seleção-e-ativação"></div>
<div id="selection-and-activation"></div>

Por predefinição, clicar no fundo de uma janela inativa limpa a seleção, como no Explorador de Ficheiros. **Manter a seleção ao clicar numa janela inativa**, em **Definições > Janelas**, permite ativá-la sem perder a seleção.

<a id="accessibility"></a>

## Acessibilidade

Quando a barra de ferramentas estiver visível, prima **Ctrl+L** para selecionar o endereço ou **Ctrl+F** para aceder à caixa de pesquisa.

Prima **Ctrl+Shift+1** para ver ícones muito grandes. Na vista de ícones, também pode [mostrar o nome completo de um ficheiro selecionado](#view-options).

Um leitor de ecrã compatível pode anunciar o nome do ficheiro selecionado e ler o caminho da pasta na barra de endereços.

<a id="integration"></a>

## Integração

<div id="integração-com-o-windows"></div>

<a id="windows-integration"></a>

### Integração do FileSpacer com o Windows

O FileSpacer pode ser definido como gestor de ficheiros predefinido durante a instalação ou em **Definições > Integração**, com **Definir como gestor de ficheiros predefinido**. Quando o FileSpacer é o gestor de ficheiros predefinido, o respetivo menu de contexto das pastas apresenta a opção **Abrir no Explorador de Ficheiros do Windows**. Se o Explorador de Ficheiros do Windows continuar a ser o gestor predefinido, o seu menu apresenta a opção **Abrir no FileSpacer**.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### Personalização da interface

<div id="personalizar-o-menu-da-barra-de-título"></div>
<div id="customize-the-title-bar-menu"></div>

O **menu da barra de título** personaliza-se em **Definições > Interface > Elementos da interface**. Os comandos são adicionados e reordenados por arrastar e largar. Para remover uma entrada, arrastá-la para fora do menu.

![Adicionar uma ação ao menu da barra de título e remover outra.](images/customize-title-menu.gif)

![O menu da barra de título com a ação Repor a disposição bloqueada.](images/customized-title-menu.png)

As entradas geridas pelo Nilesoft Shell alteram-se na sua configuração, pois as suas regras têm prioridade sobre as do FileSpacer ([ver a integração abaixo](#nilesoft-shell)).

<div id="movimento-e-redimensionamento"></div>
<div id="moving-and-resizing"></div>

É possível definir **gestos do rato para mover ou redimensionar uma janela** diretamente a partir do conteúdo, incluindo ao arrastar sobre um ficheiro. Por predefinição:

| Ação | Gesto |
| --- | --- |
| Mover | Alt + arrastar com o botão esquerdo |
| Redimensionar | Alt + arrastar com o botão direito |

![Mover uma janela com Alt e o botão esquerdo.](images/move-window.gif)

![Redimensionar uma janela com Alt e o botão direito.](images/resize-window.gif)

Se houver ficheiros selecionados, a seleção é mantida. Esc cancela a ação. Os atalhos personalizam-se em **Definições > Atalhos**. O botão esquerdo exige Alt. Utilizado sozinho, o botão direito só atua ao arrastar a partir do fundo da pasta; um clique com o botão direito sem arrastar continua a abrir o menu. O botão central pode ser utilizado sozinho.

<a id="automation"></a>

### Automatização

O FileSpacer permite-lhe interagir com o seu assistente de IA diretamente nas janelas das pastas. Pode indicar-lhe os ficheiros com que quer que trabalhe e o assistente pode mostrar-lhe os ficheiros que encontrou, criou ou alterou a seu pedido.

**Indique os ficheiros ao assistente**

Selecione ficheiros no FileSpacer e peça ao assistente, por exemplo, que os compare, os resuma ou lhes mude o nome.

- «Compara as duas faturas que selecionei.»
- «Resume os artigos selecionados na minha pasta de investigação.»
- «Muda o nome dos ficheiros selecionados de acordo com a data em que cada fotografia foi tirada.»

**O assistente mostra-lhe os ficheiros**

Por sua vez, o assistente pode mostrar-lhe os resultados do seu trabalho diretamente no FileSpacer.

- «Procura o manual de instruções da máquina de café e seleciona-o no FileSpacer.»
- «Seleciona os documentos desta pasta que abordam a transição energética.»
- «Mostra-me no FileSpacer os ficheiros que acabaste de alterar.»

Pode depois rever os ficheiros, alterar a seleção e continuar a trabalhar por conta própria ou com o assistente.

**Para que serve o skill do FileSpacer?**

O assistente utiliza as suas próprias ferramentas para procurar, analisar e alterar ficheiros. O skill limita-se a explicar-lhe como interagir com o FileSpacer através das interfaces padrão do Windows.

Transfira o skill em **Definições > Integração** (ou [diretamente do site](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) e instale-o no assistente compatível da sua preferência. [Instalação e permissões](../en/automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Privacidade e permissões</strong>
<p>O FileSpacer não inclui IA nem envia dados para serviços de IA. A instalação do skill não concede ao assistente permissões adicionais sobre o seu computador ou os seus ficheiros.</p>
<p>Se utilizar um assistente externo, verifique que dados envia e a quem. <a href="#privacy">Saiba mais sobre a privacidade</a>.</p>
</div>

**Automatização com scripts**

Também pode automatizar o FileSpacer sem um assistente de IA, escrevendo os seus próprios scripts, por exemplo em PowerShell. Para isso, dispõe das interfaces padrão do Windows, incluindo a UI Automation e as interfaces COM da Shell do Windows. O [script de exemplo](../../examples/automation/SpacerDemo.ps1) mostra como utilizá-las em conjunto.

[Guia técnico (em inglês)](../en/automation.md)

<a id="powertoys"></a>

### PowerToys

O [PowerToys](https://learn.microsoft.com/pt-pt/windows/powertoys/) reúne utilitários da Microsoft para complementar e personalizar o Windows.

<div id="powertoys-peek"></div>

O **Peek** apresenta uma pré-visualização dos ficheiros. No FileSpacer, **Pré-visualização com Espaço**, em **Definições > Integração**, permite abri-la com Espaço. O Peek tem de estar ativo no PowerToys. Versão mínima: 0.96, ou 0.102 para seleção múltipla.

<div id="powertoys-grab-and-move"></div>

O **Grab And Move** permite mover e redimensionar janelas a partir do conteúdo. Com os mesmos atalhos, tem prioridade sobre os gestos equivalentes do FileSpacer. Para os manter, excluir `FileSpacer.exe` no Grab And Move ou desativar a ferramenta.

<div id="pesquisa-e-histórico"></div>
<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

O [Everything](https://www.voidtools.com/) é uma ferramenta de pesquisa que encontra rapidamente ficheiros e pastas pelo nome. O FileSpacer permite iniciá-lo a partir do campo de pesquisa de uma pasta. A integração ativa-se em **Definições > Integração**, com deteção automática ou escolha de uma versão portátil.

**Pesquisar no Everything** inicia [a pesquisa](https://www.voidtools.com/support/everything/searching/) na pasta e nas subpastas, ou em todos os [ficheiros indexados](https://www.voidtools.com/support/everything/indexes/) com **Em todo o lado**. Os resultados abrem no Everything. Para pastas virtuais, escolher Em todo o lado. Um arranque bem-sucedido limpa o campo e o filtro local do FileSpacer.

![Uma pesquisa no FileSpacer e os resultados correspondentes no Everything, ao lado.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

O [Nilesoft Shell](https://nilesoft.org/) é uma extensão do Windows que permite personalizar o aspeto e os comandos dos menus de contexto. Se for utilizado, também pode gerir os menus do FileSpacer.

O FileSpacer compõe o menu da barra de título e o Nilesoft Shell aplica depois as suas regras, que têm prioridade. A [referência de configuração](nilesoft-shell.md) descreve as definições visuais e o acesso às ações do FileSpacer.

Se os menus abrirem com atraso, a definição `showdelay` do Nilesoft Shell permite eliminá-lo, em todas as aplicações ou apenas no FileSpacer ([configuração](nilesoft-shell.md#menu-opening-delay)).

São recomendados [cantos retos](nilesoft-shell.md#recommended-menu-appearance) nos três menus: o menu pendente da barra de título, **…** e **Ver**.

**Menu de navegação**

| Cantos predefinidos | Cantos retos recomendados |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Menu de navegação da barra de título com os cantos arredondados predefinidos do tema Modern." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="O mesmo menu de navegação com os cantos retos recomendados." width="320"> |

**Menu principal**

| Cantos predefinidos | Cantos retos recomendados |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Menu principal com os cantos arredondados predefinidos do tema Modern." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="O mesmo menu principal com os cantos retos recomendados." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Atualizações e resolução de problemas

<div id="definições-e-atualizações"></div>
<div id="settings-and-updates"></div>

**Definições > Acerca de** permite procurar atualizações e ativar as verificações semanais, desativadas por predefinição. A transferência e a instalação exigem confirmação.

<div id="dados-locais"></div>
<div id="local-data"></div>

Na mesma página, **Manutenção > Repor o estado de todas as pastas** fecha as janelas e elimina as suas disposições, históricos e bloqueios. Os ficheiros e as preferências gerais são mantidos.

A reposição das preferências e a resolução avançada de problemas estão descritas na [nota técnica](../en/README.md#local-data), em inglês.

<a id="privacy"></a>

## Privacidade

O FileSpacer não inclui telemetria, acompanhamento da utilização nem publicidade. Nenhum relatório de falha é enviado automaticamente. A partilha é facultativa e pode revelar caminhos de ficheiros ou partes da memória.

**Inteligência artificial e automatização**

O FileSpacer não inclui IA nem envia dados para serviços de IA.

As [funções de automatização](#automation) do FileSpacer utilizam as interfaces padrão do Windows, incluindo as utilizadas pelo software de acessibilidade. Não requerem uma ligação a um serviço de IA.

**A instalação do FileSpacer ou do respetivo skill não concede permissões adicionais aos assistentes de IA instalados no seu computador.** O skill contém apenas instruções para o assistente, metadados e uma licença. Não contém código executável nem altera as permissões do Windows.

O assistente já deve dispor das ferramentas e permissões necessárias para interagir com o ambiente de trabalho ou aceder aos seus ficheiros.

Se utilizar um assistente ou outra ferramenta externa, verifique que dados pode partilhar com terceiros. Os nomes dos ficheiros, os caminhos, as seleções e os termos de pesquisa podem ser informações sensíveis, independentemente do conteúdo dos documentos.

**Atualizações**

As atualizações contactam o GitHub, que recebe o endereço IP e a versão da aplicação, mas nenhum caminho de ficheiro ou estado de pasta.

**Transferência de ficheiros de símbolos**

Para acelerar a gestão de pastas grandes (a partir de mil elementos), o FileSpacer transfere ficheiros de símbolos da Microsoft, que recebe o endereço IP e a versão dos componentes do Windows em causa, mas nenhum caminho de ficheiro ou estado de pasta. Uma notificação assinala cada transferência, que pode ser desativada em **Definições > Ficheiros**.

**Unidades de rede**

As credenciais das unidades de rede são geridas diretamente pelo Windows. O FileSpacer não as lê nem guarda.

**Everything**

Uma pesquisa do Everything envia a consulta e, quando limitada a uma pasta, o respetivo caminho para a aplicação Everything local.
