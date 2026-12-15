<a id="changelog"></a>

# Histórico de versões

<a id="190"></a>

## 1.9.0

- Ao arrastar um item, mantenha-o sobre uma pasta para a abrir. Solte o item sobre o ícone de uma pasta ou no fundo da janela. Nas definições das janelas, pode ajustar o tempo de espera (um segundo por predefinição) e escolher se a pasta de destino fica aberta.
- Foi corrigido um erro na pré-visualização que impedia a personalização do menu da barra de título com o Nilesoft Shell 1.9.15.
- «Reabrir a última janela fechada» volta agora a abrir a pasta fechada durante a navegação em vez de uma janela anterior.

<a id="180"></a>

## 1.8.0

- Foram corrigidos os atrasos ao abrir unidades de rede, incluindo a partir do Acesso rápido.
- Utilize **Ver > Mostrar ficheiros ocultos** para mostrar ou ocultar ficheiros e pastas ocultos no FileSpacer e no Explorador de Ficheiros do Windows. A definição dos ficheiros protegidos do sistema mantém-se inalterada.
- As funcionalidades de acessibilidade do Windows permitem que o NVDA e o Narrador do Windows anunciem os nomes dos ficheiros selecionados no FileSpacer. Também pode utilizar scripts para automatizar tarefas como procurar e selecionar ficheiros.
- O skill opcional do FileSpacer permite que um agente de IA compatível controle o FileSpacer a seu pedido através das funcionalidades de acessibilidade do Windows. Transfira o skill em **Definições > Integração** e configure o agente que preferir. Não precisa de saber programar.

<a id="174"></a>

## 1.7.4

- A ajuda integrada esclarece agora que a versão 1.7.2 não foi publicada.

<a id="173"></a>

## 1.7.3

- Se uma pasta demorar a carregar, fechar a janela cancela o carregamento, mesmo com Ctrl+W.
- O menu da barra de título abre mais depressa quando várias outras janelas do FileSpacer demoram a responder.

<a id="172"></a>

## 1.7.2

- Esta versão não foi publicada. As novidades estão incluídas na [versão 1.7.3](#173).

<a id="171"></a>

## 1.7.1

- Corrigir a falha das atualizações enquanto as Opções de Pastas estão abertas a partir do FileSpacer e recorrer à caixa de diálogo padrão do Windows quando não pode ser adaptada.
- Corrigir as posições guardadas dos ícones que não eram aplicadas após a remoção de um ficheiro (e ainda: uma falsa mensagem «não encontrado» na barra de endereço, menus de itens bloqueados e o espaçamento dos ícones do Explorador de Ficheiros ignorado em arranques lentos).
- Mostrar o ícone do FileSpacer junto a Definições do FileSpacer.

<a id="170"></a>

## 1.7.0

- Usar menos CPU em pastas grandes (poupança medida: cerca de 10% na vista Ícones e 8% na vista Detalhes).
- Melhorar a capacidade de resposta, sobretudo quando as localizações respondem lentamente, e reduzir os atrasos ao sair causados por tarefas em segundo plano.

<a id="161"></a>

## 1.6.1

- Ajustar o espaçamento horizontal e vertical dos ícones por pasta no menu Ver, com atualização em tempo real opcional e reposições separadas.
- Reorganizar as preferências e adicionar um separador Ficheiros com um comando para repor o espaçamento predefinido dos ícones em todas as pastas.

<a id="160"></a>

## 1.6.0

- Permitir que as regras do Nilesoft Shell se apliquem ao menu Ver separadamente do menu da aplicação na barra de ferramentas.
- Abrir as Opções de Pastas do Windows a partir do menu da barra de ferramentas, mostrar apenas as opções relevantes para o FileSpacer e atualizar as janelas de pastas abertas ao aplicar as alterações.
- Suportar ícones personalizados para partilhas de rede através do formato padrão `desktop.ini` do Windows.

<a id="152"></a>

## 1.5.2

- Corrigir a posição de uma pasta nunca visitada, que ignorava a janela de origem quando a abertura da pasta fechava essa janela.
- Corrigir o agrupamento na barra de tarefas: usar o ícone do FileSpacer nas janelas agrupadas, permitir afixar a aplicação e aplicar imediatamente as alterações ao agrupamento nas janelas de pastas abertas.
- Corrigir os ícones mal posicionados ao reabrir uma pasta grande cuja disposição tinha sido guardada por uma versão anterior com outra escala do ecrã.

<a id="151"></a>

## 1.5.1

- Corrigir o comando **Fechar todas as janelas** do botão da barra de tarefas, que fechava apenas algumas das janelas de pastas.

<a id="150"></a>

## 1.5.0

- Preservar as posições livres dos ícones ao passar pela vista Conteúdo e regressar, mesmo depois de voltar a abrir a pasta.
- Adicionar três modos de disposição de ícones mutuamente exclusivos: Automática, Na grelha e Livre, com uma pré-visualização do destino ao arrastar nos modos Automática e Na grelha.
- Abrir mais rapidamente o menu Ver, mantendo a personalização do Nilesoft.
- Manter a disposição nativa em linhas das vistas Mosaicos e Conteúdo, sem disposição livre dos ícones, realinhamento ou Snap.
- Adicionar as oito vistas do Explorador de Ficheiros: Ícones extra grandes, Ícones grandes, Ícones médios, Ícones pequenos, Lista, Detalhes, Mosaicos e Conteúdo, com os atalhos Ctrl+Shift+1 a 8.
- Adicionar o comando **Realinhar os ícones** para reajustar uma vez a disposição atual e **Snap** durante o arrasto: manter **S** premido para alinhar apenas os ícones arrastados à grelha do Windows, sem mover os restantes, com uma moldura de destino semitransparente do tamanho do ícone.
- Reconstruir a base de dados se estiver danificada.
- Disponibilizar «Abrir no FileSpacer» nos menus de contexto das pastas de todos os programas.
- Corrigir vários problemas de apresentação e introdução de dados: perda das posições livres em Ícones pequenos, passos de Ctrl+roda diferentes dos do Explorador de Ficheiros, repetição automática de Backspace, valores numéricos inválidos nas preferências, origem da animação de abertura para diferentes valores de PPP, posição de deslocamento ao reabrir no Windows 11 e bloqueio prolongado com ícones dispersos ao reabrir uma pasta grande com uma escala de ecrã superior a 100 %.
- Manter as proporções das colunas da vista Detalhes que preenchem a janela ao fechar e reabrir uma pasta.
- Adicionar uma opção para desativar a transferência de símbolos da Microsoft que acelera as pastas grandes e apresentar uma notificação quando ocorrer.
- Parar as tentativas diárias de preparação da aceleração de pastas grandes após três falhas iguais e remover os dados relativos às versões do Windows substituídas.
- Restaurar a aceleração da seleção em pastas grandes nas versões atuais do Windows 11, onde uma atualização do Windows a tinha desativado.
- Fazer com que Ctrl+Backspace inverta a definição da janela de origem, tal como Ctrl nas restantes formas de abrir uma pasta.
- Apresentar uma barra de progresso na barra de endereço e no botão da barra de tarefas enquanto uma pasta grande ou lenta está a ser carregada.

<a id="142--2026-11-12"></a>

## 1.4.2 — 2026-11-12

- Adicionar menus de contexto nativos ao clicar com o botão direito nas pastas do Acesso rápido.
- Corrigir o ícone do botão Acesso rápido no Windows 11.
- Adaptar as cores dos ícones dos botões de navegação ao tema do Windows.
- Alargar ao Windows 11 a grande aceleração de Selecionar tudo e da remoção da seleção de milhares de ficheiros nas vistas Shell clássicas.
- Corrigir o bloqueio de todas as janelas de pastas durante cópias demoradas por arrastar e largar entre janelas do FileSpacer.
- Apresentar apenas o comando «Abrir em…» do outro gestor de ficheiros nos menus de contexto das pastas.
- Adicionar uma animação fluida de contorno pontilhado ao abrir pastas, com ativação global e ajuste da duração nas preferências gerais.

<a id="141--2026-11-09"></a>

## 1.4.1 — 2026-11-09

- Explicar os erros da base de dados do estado das pastas com um diagnóstico que se pode copiar, acesso à pasta de dados e identificação de processos quando disponível. Propor a reposição após confirmação, com uma cópia de segurança completa, se não for possível carregar ou recuperar a base de dados.
- Evitar escritas desnecessárias no histórico de pesquisa ao aplicar preferências inalteradas, para que uma base de dados do estado das pastas indisponível não bloqueie este passo antes de uma atualização automática.

- Corrigir o bloqueio do redimensionamento da barra de ferramentas após abrir o respetivo menu ou as Definições, incluindo na vista Detalhes com redimensionamento diferido das colunas.

<a id="140--2026-11-09"></a>

## 1.4.0 — 2026-11-09

- Preservar as posições livres guardadas dos ícones quando a Shell comunica a conclusão de uma enumeração vazia antes de carregar o conteúdo da pasta.
- Manter disponíveis o menu Ver e o posicionamento livre dos ícones quando o estado guardado da pasta está temporariamente indisponível para leitura.
- Carregar o ícone do botão Acesso rápido diretamente da Shell do Windows.
- Adicionar o redimensionamento automático das colunas na vista Detalhes, com atualização contínua opcional.
- Adicionar atalhos do Explorador de Ficheiros e adaptações ao modo espacial (Ctrl+N e Ctrl+Retrocesso).
- Acelerar significativamente a redução de seleções grandes com um clique num item ou no fundo das vistas clássicas do Shell, com recurso automático e silencioso à alternativa quando a funcionalidade privada do Windows não estiver disponível.
- Acelerar a leitura de seleções completas e de grandes seleções parciais nas vistas de ícones com posicionamento livre através das API públicas do Windows.
- Ativar ou desativar globalmente as miniaturas do Windows no menu Ver.
- Restaurar a posição de deslocamento de uma pasta ao reabrir a sua janela.
- Posicionar novas janelas com base no tamanho e na posição normais das janelas existentes do FileSpacer, incluindo janelas maximizadas, minimizadas ou encaixadas.
- Aceleração massiva de «Selecionar tudo» e da desseleção de milhares de ficheiros nas vistas clássicas do Shell. Esta otimização utiliza funções privadas do Windows cuja disponibilidade e comportamento não são garantidos. Se estas funções estiverem ausentes ou forem incompatíveis, o FileSpacer recorre automática e silenciosamente às funções públicas, sem os ganhos de desempenho.

<a id="132--2026-11-04"></a>

## 1.3.2 — 2026-11-04

- Adicionar polaco, neerlandês e ucraniano à aplicação.

<a id="131--2026-11-03"></a>

## 1.3.1 — 2026-11-03

- Corrige a abertura com o gestor de ficheiros predefinido que selecionava outra aplicação em vez do FileSpacer.

<a id="130--2026-11-02"></a>

## 1.3.0 — 2026-11-02

- Corrige o acesso concorrente ao estado das pastas, preserva alterações durante a recuperação diferida e reduz o redesenho de grandes disposições livres de ícones.
- Evita movimentos de janela e menus de contexto indesejados após gestos interrompidos.

- Adiciona pré-visualizações opcionais do PowerToys Peek e deixa o Grab And Move tratar os gestos de janela em conflito.
- Personaliza o menu da barra de título em sete idiomas, com arrastar e largar, predefinições e aparência nativa ou do Nilesoft Shell.
- Adiciona ações sobre disposições guardadas, ajuste ao conteúdo, fecho de janelas descendentes ou de outras janelas, grupos de pastas com nome e comandos estáveis do Nilesoft.
- Corrigir as junções entre as faces verdes do ícone da aplicação.

<a id="123--2026-10-30"></a>

## 1.2.3 — 2026-10-30

- Restaurar as janelas de pastas na mesma instalação do FileSpacer após uma atualização.
- Corrige as identidades, as sobreposições de ícones e as notificações de pastas na ordenação mista. Conserva as posições livres dos ícones e usa vistas nativas quando o fornecedor está indisponível ou é incompatível.
- Garante uma única janela de Preferências entre processos e corrige a validação dos atalhos, os caminhos do Everything, as teclas de acesso e as traduções regionais.
- Corrige o fecho de pastas, os cliques de ativação e a reposição após a pré-visualização do menu Ver.
- Corrigir a atualização das Listas de Atalhos.
- Adicionar ajuda multilingue offline acessível através de F1 e Acerca de.

<a id="122--2026-10-28"></a>

## 1.2.2 — 2026-10-28

- Corrige a utilização do fornecedor de pastas personalizado na ordenação mista com ícones dispostos livremente. Usa o fornecedor nativo no posicionamento livre e muda de fornecedor ao confirmar uma disposição ordenada, conservando as posições guardadas dos ícones, a seleção e o foco.

<a id="121--2026-10-28"></a>

## 1.2.1 — 2026-10-28

- Reduz a apresentação transitória de ícones genéricos ao abrir pastas com ordenação mista. Prepara os ícones visíveis na cache do Windows antes de mostrar a vista nativa, com um tempo de espera limitado para os manipuladores de ícones lentos.

<a id="120--2026-10-28"></a>

## 1.2.0 — 2026-10-28

- Adiciona a ordenação mista opcional de pastas e ficheiros do sistema de ficheiros em Apresentação → Ficheiros, conservando a vista nativa do Windows e o estado guardado das pastas. A opção está desativada por predefinição.
- Adiciona traduções da interface para alemão, italiano, espanhol, português (Portugal) e grego, além de inglês e francês.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.10...v1.2.0)

<a id="1110--2026-10-27"></a>

## 1.1.10 — 2026-10-27

- Corrige falhas ao encerrar causadas pela inicialização antecipada de dados de pastas locais ao thread em threads de trabalho tardias da Shell.
- Oferece Abrir no Explorador de Ficheiros do Windows nos menus de contexto das pastas quando o FileSpacer é predefinido, e Abrir no FileSpacer no caso contrário.
- Corrige a abertura de atalhos de servidores e partilhas de rede no Explorador de Ficheiros quando o FileSpacer é predefinido.
- Aumenta o ícone da aplicação no separador Acerca de para 48 píxeis à escala de 100 %, com o texto ao lado.
- Mantém os títulos das janelas maximizadas totalmente visíveis e estende a barra de ferramentas por toda a largura disponível.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.9...v1.1.10)

<a id="119--2026-10-27"></a>

## 1.1.9 — 2026-10-27

- Mostra uma pré-visualização dos modos ao passar o ponteiro pelo menu Ver, com reposição progressiva em caso de cancelamento e uma opção ativada por predefinição em Apresentação.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.8...v1.1.9)

<a id="118--2026-10-27"></a>

## 1.1.8 — 2026-10-27

- Substituir o ícone da aplicação por uma projeção de tesserato, mantendo os tamanhos pequenos otimizados.
- Clarifica os rótulos ingleses e franceses das definições e agrupa as opções de bloqueio das janelas.
- Adiciona uma opção para ocultar o indicador de cadeado das janelas bloqueadas sem alterar o bloqueio do estado.
- Usa os fundos nativos do tema do Windows nas páginas de definições e nos controlos dos atalhos.
- Explica o posicionamento das janelas e o agrupamento na barra de tarefas com descrições normais do Windows junto às opções.
- Associa as definições à janela de pasta que as abriu e descarta as alterações pendentes quando esta é fechada. As operações de manutenção confirmadas fecham as definições sem aplicar alterações pendentes.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.7...v1.1.8)

<a id="117--2026-10-26"></a>

## 1.1.7 — 2026-10-26

- Minimiza a sobreposição de janelas novas com geometria exata, procurando primeiro espaço livre. Muda o nome da opção geral para «Minimizar a sobreposição de janelas».

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.6...v1.1.7)

<a id="116--2026-10-26"></a>

## 1.1.6 — 2026-10-26

- Corrige as janelas de pastas que permaneciam abertas quando uma pasta superior era eliminada ou movida para a Reciclagem.
- Impede que as Listas de Atalhos proponham reabrir pastas que deixaram de estar disponíveis.
- Reduz a sobreposição ao posicionar janelas sem posição guardada, ignorando a janela de origem substituída durante a navegação espacial. Ativa este comportamento por predefinição com uma opção em Geral > Navegação de pastas.
- Move a manutenção do estado das pastas de Geral para Acerca de.
- Abre novas janelas com uma proporção equilibrada de 4:3 (580 × 435 a 96 DPI), conservando a altura existente e respeitando as dimensões configuradas e o tamanho guardado de cada pasta.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.5...v1.1.6)

<a id="115--2026-10-26"></a>

## 1.1.5 — 2026-10-26

- Corrige a criação involuntária de um atalho após Alt + duplo clique seguido de movimento do rato. Conserva as propriedades nativas, a seleção e o foco sem reproduzir uma pressão mantida de um botão.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.4...v1.1.5)

<a id="114--2026-10-25"></a>

## 1.1.4 — 2026-10-25

Esta versão baseia-se na 1.1.3, que já oferece gestos configuráveis de teclado e rato para mover e redimensionar janelas.

- Adiciona a pesquisa externa opcional com o Everything: deteção automática, caminho manual do executável, âmbito limitado à pasta e subpastas ou em todo o lado e erros de arranque explícitos.
- Mostra automaticamente o Everything e as pesquisas recentes ao ativar o campo existente, sem um botão adicional. Conserva a pesquisa nativa, a filtragem imediata e a reutilização de consultas locais.
- Memoriza por predefinição cinco pesquisas recentes por pasta entre sessões, com um limite de zero a vinte independente do Everything. Conserva os dados existentes e limpa o histórico segundo a política prudente do estado das pastas.
- Mostra o ícone do executável do Everything no tamanho adequado, com extração em segundo plano e uma cache em memória atualizada quando o executável muda.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.3...v1.1.4)

<a id="113--2026-10-25"></a>

## 1.1.3 — 2026-10-25

- Adiciona o separador Atalhos às definições para configurar ou desativar os gestos de movimento e redimensionamento com teclas modificadoras e os botões esquerdo, central ou direito, com captura direta e validação de conflitos.
- Deixa a gestão de Alt + duplo clique nas propriedades à vista nativa do Explorador.
- Restaura os nomes completos sobre fundo opaco para um único elemento selecionado no modo Ícones. As seleções múltiplas conservam a apresentação nativa do Windows. O texto da preferência esclarece agora o seu âmbito.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.2...v1.1.3)

<a id="112--2026-10-25"></a>

## 1.1.2 — 2026-10-25

- Adiciona o bloqueio opcional da geometria e da apresentação guardadas de uma janela através do menu do título. Permite alterações temporárias e continua a guardar normalmente as posições individuais dos ícones.
- Mostra um indicador de cadeado Small & Flat nos ícones de pastas bloqueadas, com ICO nativos de várias resoluções, adaptação ao DPI e cores de alto contraste.
- Confirma a desativação global do bloqueio, remove os bloqueios guardados de pastas abertas e fechadas e retoma o armazenamento normal entre processos.
- Reabrir uma pasta fechada com Ctrl+Shift+T ou as Listas de Atalhos volta a colocar no topo dos modos Detalhes e Lista a linha que aí se encontrava ao fechar.
- O diagnóstico de falhas continua a escrever um minidump e um relatório nos dados locais da aplicação. Remove a atribuição à antiga apresentação de nomes completos, a alteração automática da respetiva preferência e o reinício.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.1...v1.1.2)

<a id="111--2026-10-24"></a>

## 1.1.1 — 2026-10-24

- Restaura a ativação que conserva a seleção: o primeiro clique no fundo vazio de uma pasta inativa ativa a janela sem limpar a seleção. A preferência volta a estar ativada.
- Corrige uma falha ao fechar uma janela de pasta enquanto a vista da Shell é atualizada, com Atualizar, filtro por nome ou comandos da Shell Atualizar/Novo.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.1.0...v1.1.1)

<a id="110--2026-10-24"></a>

## 1.1.0 — 2026-10-24

- Reorganiza as vistas das pastas para utilizar as implementações da Windows Shell através das API COM públicas, em vez de adaptar os controlos internos da Shell.
- Mantém o estado espacial das janelas, a seleção e o foco, as posições dos ícones e a filtragem associados ao armazenamento SQLite de produção e aos eventos públicos da Shell.
- Conserva os comandos nativos dos ficheiros e os gestos Alt do FileSpacer para mover, redimensionar e abrir propriedades.
- Abre o Painel de Controlo numa janela própria do Windows, conservando a pasta de origem e a seleção.
- Remove a seleção automática da pasta de origem ao subir a uma pasta superior por motivos ergonómicos: seleções posteriores com Ctrl não devem abrir ambas as pastas por engano.
- Aceita três diferenças nesta versão: não estão disponíveis a apresentação personalizada de nomes selecionados completos sobre fundo opaco, a conservação da seleção na ativação nem a reposição exata do deslocamento. Desativa os dois controlos de definições inativos, mantendo as preferências guardadas.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.8...v1.1.0)

<a id="108--2026-10-22"></a>

## 1.0.8 — 2026-10-22

- Move janelas com Alt + arrastar com o botão esquerdo e redimensiona-as com Alt + arrastar com o botão direito a partir da área principal de ficheiros, conservando a seleção.
- Mantém ativa a vista clássica da Shell independentemente da preferência de apresentação dos nomes completos dos elementos selecionados.
- Aplica o tema do Nilesoft Shell ao menu dos modos de apresentação.
- Evita demoras prolongadas ao encerrar causadas pelas caches passivas de ícones da Shell, conservando as referências de tempo de vida adquiridas pelos comandos da Shell invocados explicitamente.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.7...v1.0.8)

<a id="107--2026-10-20"></a>

## 1.0.7 — 2026-10-20

- Seleciona a pasta subordinada de origem ao abrir uma pasta superior, conservando a seleção das janelas já abertas.
- Corrige a filtragem dos nomes ao submeter, alterar ou limpar uma consulta.
- Restaura o ícone nativo do Acesso rápido do Windows e centra os botões Acesso rápido e Configuração.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.6...v1.0.7)

<a id="106--2026-10-11"></a>

## 1.0.6 — 2026-10-11

- Restaura automaticamente as janelas de pastas abertas após uma atualização a partir da aplicação, conservando as posições, os tamanhos e as definições de apresentação guardados.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.5...v1.0.6)

<a id="105--2026-10-11"></a>

## 1.0.5 — 2026-10-11

- Procura atualizações de forma assíncrona na página Acerca de, com um botão de instalação e texto de estado adequados.
- Transfere as atualizações numa janela de progresso separada e cancelável, mantendo utilizáveis as janelas de pastas.
- Verificar o tamanho e o SHA-256 da atualização antes de fechar o FileSpacer para a aplicar.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.4...v1.0.5)

<a id="104--2026-10-11"></a>

## 1.0.4 — 2026-10-11

- Adiciona um comando ao menu do título para fechar as janelas das pastas superiores.
- Reabre pastas fechadas através do menu do título, das Listas de Atalhos ou de Ctrl+Shift+T, restaurando a apresentação, a seleção e a posição de deslocamento.
- Adiciona às Listas de Atalhos da barra de tarefas as pastas afixadas no Acesso rápido do Explorador.
- Mostra o comando de reabertura apenas se a última pasta fechada não estiver já aberta, com o nome e o ícone nativo.
- Exclui a janela atual da lista de janelas do menu do título.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.3...v1.0.4)

<a id="103--2026-10-11"></a>

## 1.0.3 — 2026-10-11

- Restaura as verificações manuais e as verificações semanais opcionais de atualizações através das versões GitHub do FileSpacer, desativadas por predefinição.


- Conserva a gestão nativa da Shell de Alt + duplo clique e Alt + Enter nas propriedades das pastas.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.2...v1.0.3)

<a id="102--2026-10-11"></a>

## 1.0.2 — 2026-10-11

- Aplica os temas do Nilesoft Shell ao menu de pastas da barra de título independentemente da seleção dos ficheiros, mantendo os comandos nativos da Shell.
- Permite personalizações Nilesoft separadas para os menus da barra de título e da barra de ferramentas.
- Centra a seta do menu pendente da barra de título.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.1...v1.0.2)

<a id="101--2026-10-09"></a>

## 1.0.1 — 2026-10-09

- Ativa os controlos nativos Minimizar e Maximizar e corrige os botões do título nas janelas maximizadas.
- Guardar e restaurar o estado maximizado separadamente da geometria normal da janela.
- Usa as animações nativas da barra de tarefas e as propriedades de reinício específicas de cada pasta.
- Aplica as preferências de agrupamento da barra de tarefas às janelas novas e esclarece este comportamento nas definições.
- Permite eliminar pastas abertas e limpa o estado guardado correspondente.
- Impede que a aplicação e o assistente de recuperação bloqueiem pastas através da sua pasta de trabalho.
- Preservar os caminhos absolutos das pastas durante a recuperação após falha.
- Restaura imediatamente os nomes normais depois de retirar a seleção, quando a apresentação do nome completo está ativada.
- Liberta as interfaces da Shell em cache ao fechar as janelas de pastas e corrige o tratamento das notificações da Shell.

[Todas as alterações](https://github.com/LeBenco/FileSpacer/compare/v1.0.0...v1.0.1)

<a id="100--2026-10-09"></a>

## 1.0.0 — 2026-10-09

- Primeira versão do FileSpacer para Windows 10 ou posterior, x64, baseada no ChromaFiler.
- Oferece navegação espacial com uma janela por pasta e estado persistente de janelas, vistas, ícones e filtros guardado em SQLite.
- Acompanha as mudanças de localização e de nome das pastas e ativa a janela existente ao reabrir uma pasta.
- Fecha por predefinição a janela de origem ao abrir uma pasta ou a pasta superior, com comportamento configurável e Ctrl para o inverter.
- Adiciona um trilho de navegação, uma barra de caminho editável e um filtro de nomes com filtragem opcional enquanto escreve.
- Oferece elementos configuráveis da barra de ferramentas, uma barra de estado inferior e preferências de agrupamento na barra de tarefas.
- Adiciona a apresentação experimental opcional dos nomes completos dos elementos selecionados.
- Oferece interfaces inglesa e francesa, com o inglês como alternativa.
- Adiciona a recuperação de falhas e os comandos de manutenção para repor preferências ou o estado guardado das pastas.
- Remove a navegação em colunas Miller, o editor de texto integrado, as janelas de pré-visualização e o painel flutuante.

[Histórico da versão](https://github.com/LeBenco/FileSpacer/commits/v1.0.0)
