# SteamBox-Update

Recriação e atualização do projeto Steam Box para Xbox, originalmente associado a LeeHinze.

> **Status: planejamento e reconstrução.** Os itens descritos neste README são objetivos do projeto; não significam que já estejam implementados ou que todos os jogos funcionem.

## Objetivo

Investigar e desenvolver uma solução para executar jogos de PC compatíveis no Xbox, com uma interface adequada ao console e gerenciamento centralizado dos jogos.

O projeto será reconstruído gradualmente, preservando a referência ao trabalho original e atualizando sua arquitetura conforme os testes no Xbox.

## Objetivos de compatibilidade

### Steam

- Investigar e corrigir a inicialização do cliente Steam.
- Avaliar login, conexão e funcionamento dos serviços necessários.
- Planejar instalação, atualização, verificação e desinstalação de jogos pela biblioteca Steam.
- Exibir progresso de downloads e espaço de armazenamento.

A instalação de jogos depende de o cliente Steam e seus componentes necessários funcionarem no ambiente de execução do Xbox. Isso ainda precisa ser validado; não é uma funcionalidade garantida.

### Engines e tecnologias de jogos

A compatibilidade será avaliada por jogo, versão, arquitetura, dependências e APIs gráficas — não apenas pelo nome da engine.

**3D**
- Unreal Engine 3, 4 e 5
- Unity
- Godot
- CryEngine
- Open 3D Engine (O3DE)
- Source Engine
- id Tech

**2D e multiplataforma**
- GameMaker
- RPG Maker
- Construct
- Defold
- Cocos2d-x
- MonoGame
- SDL

Essas engines são alvos de investigação, não uma promessa de compatibilidade universal.

## Recursos planejados

- Interface adaptada para televisão e navegação com controle Xbox.
- Suporte a controle, teclado e mouse quando disponíveis.
- Biblioteca e gerenciamento de jogos.
- Gerenciamento de armazenamento e arquivos.
- Logs e relatórios de diagnóstico.
- Identificação de arquitetura e dependências dos jogos.
- Testes de compatibilidade por jogo e por API gráfica.

## Compatibilidade e limitações

O ambiente do Xbox impõe restrições próprias de execução, permissões, memória, armazenamento e acesso a APIs. Jogos Windows tradicionais podem depender de serviços, drivers, anti-cheat, launchers ou recursos do sistema que não estão disponíveis nesse ambiente.

DirectX 9, DirectX 11, DirectX 12, Vulkan e OpenGL serão avaliados conforme o ambiente realmente permitir. A presença de uma API ou camada de tradução não garante que um jogo funcione.

Recursos avançados da Unreal Engine 5, como Nanite e Lumen, exigem avaliação individual e podem não ser suportados.

## Desenvolvimento

O trabalho será dividido em etapas:

1. Inspecionar e documentar a base original disponível.
2. Definir a arquitetura e os limites do ambiente Xbox.
3. Criar uma inicialização estável e registrar logs.
4. Investigar o funcionamento do Steam.
5. Implementar gerenciamento de biblioteca e instalação, se tecnicamente viável.
6. Testar jogos representativos de cada engine.
7. Melhorar compatibilidade, interface e desempenho com base nos resultados.

## Contribuições e testes

Relatórios de teste devem informar, sempre que possível:

- Modelo do Xbox e versão do sistema.
- Versão do SteamBox.
- Nome e versão do jogo.
- Engine e arquitetura (x86 ou x64).
- API gráfica utilizada.
- Logs completos e etapas para reproduzir o problema.

## Aviso

Este é um projeto independente e experimental. Não é um produto oficial da Valve, Steam, Microsoft, Xbox ou dos fabricantes das engines citadas. Marcas e nomes pertencem aos seus respectivos proprietários.

## Créditos

- Projeto original: LeeHinze.
- Repositório de atualização e reconstrução: [Bluey683/SteamBox-Update](https://github.com/Bluey683/SteamBox-Update).
