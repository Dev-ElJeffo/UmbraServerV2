# GUIA — Backup e restauração do banco (UE 5.6.1)

Leva o banco `umbra_eternum` **inteiro** de uma máquina para outra: estrutura, dados, procedures, triggers e eventos. Os scripts fazem o dump, conferem o resultado e nunca mostram a senha. Não há nada para fazer no Editor nem no Manager.

## Objetivo

- Guardar uma cópia completa e consistente do banco num único `.zip`.
- Recriar o banco igual numa instalação nova, com conferência automática de tabelas e linhas.
- Manter no git só a **estrutura** do banco (`schema_umbra_eternum.sql`), sem dados.
- Sem mudança de servidor, PHP, protocolo ou Manager.

## Arquivos

| Arquivo | Uso |
|---|---|
| `scripts_main\db\backup_database.bat` / `.ps1` | Gera o backup |
| `scripts_main\db\restore_database.bat` / `.ps1` | Restaura um backup e confere |
| `scripts_main\db\_db_common.ps1` | Funções comuns (não rodar sozinho) |
| `scripts_main\db\schema_umbra_eternum.sql` | Só a estrutura (versionado; regerado com `-SchemaOnly`) |
| `backups\db\umbra_eternum_AAAA-MM-DD_HHMM.zip` | Backups gerados (**fora do git**, no `.gitignore`) |

> O `.zip` tem contas, hashes de senha e dados de jogadores. Guarde num lugar seguro e **não** commite nem mande por chat aberto.

---

## 0) Pré-requisitos

1. MySQL rodando: o serviço `MySQL80` (MySQL 8.0). O script acha sozinho o `mysqldump`/`mysql` em `C:\Program Files\MySQL\MySQL Server *\bin` ou `C:\wamp64\bin\mysql\*\bin`; para outro caminho, use `-MySqlBin "<pasta bin>"`.
2. Usuário e senha do MySQL (padrão `root` em `localhost:3306`).
3. Na máquina nova: mesmo MySQL 8.x (recomendado). Ver a seção 4 para MariaDB.

**Senha** (em ordem de prioridade):
- parâmetro `-Password '...'`;
- variável de ambiente `MYSQL_ROOT_PASSWORD`;
- se nenhuma das duas, o script **pergunta** (digitação escondida).

Ela vai para um arquivo temporário de opções do MySQL, apagado no fim; não aparece na linha de comando nem na tela.

---

## 1) Fazer o backup (máquina de origem)

1. Recomendado para migração: **parar a zone e o Manager** (o backup funciona com tudo no ar, mas a contagem de linhas do manifesto é feita um instante antes do dump e pode diferir por alguns registros).
2. Dar **dois cliques** em `scripts_main\db\backup_database.bat` (ou no PowerShell: `.\scripts_main\db\backup_database.ps1`).
3. Digitar a senha quando pedir.
4. Saída esperada:

```
[backup] Gerando dump de 'umbra_eternum' (100 tabelas)...
[backup] OK: D:\UmbraServerV2\backups\db\umbra_eternum_2026-12-05_1505.zip (0,19 MB, 100 tabelas, 10698 linhas)
```

O `.zip` contém:
- `umbra_eternum_<data>.sql`: o dump completo, com `--single-transaction`, utf8mb4, routines/triggers/events e BLOBs em hex;
- `umbra_eternum_<data>.manifest.json`: o banco, a data, a versão do MySQL, o charset/collation, o SHA-256 do dump e a lista de tabelas com a quantidade de linhas.

**Opções:**

| Parâmetro | Padrão | Uso |
|---|---|---|
| `-OutputDir D:\UmbraBackups` | `backups\db` | Pasta de saída |
| `-Keep 20` | 10 | Quantos backups manter (os mais antigos são apagados; 0 = manter todos) |
| `-KeepSql` | desligado | Deixa também o `.sql` solto ao lado do `.zip` |
| `-SchemaOnly` | — | Só estrutura em `scripts_main\db\schema_umbra_eternum.sql` (sem dados, sem `AUTO_INCREMENT=N`, sem data no cabeçalho) |
| `-Database`, `-DbHost`, `-Port`, `-User` | `umbra_eternum`, `localhost`, 3306, `root` | Outro banco/servidor |

## 2) Levar para a outra máquina

1. Copiar o `.zip` (pen drive, rede interna, nuvem privada).
2. Clonar o repositório na máquina nova (os scripts vêm junto).
3. Instalar o MySQL 8 e criar o usuário/senha (o `config/server.json` e o `www/umbra_api/config/database.php` da máquina nova precisam apontar para ele).

## 3) Restaurar (máquina de destino)

1. **Arrastar o `.zip`** sobre `scripts_main\db\restore_database.bat`, ou no PowerShell:

```powershell
.\scripts_main\db\restore_database.ps1 D:\caminho\umbra_eternum_2026-12-05_1505.zip
```

2. Digitar a senha.
3. Se o banco já existir com tabelas, o script avisa que vai **apagar e recriar** e pede para **digitar o nome do banco** (`umbra_eternum`) para confirmar. Qualquer outra resposta cancela.
4. O script:
   - confere o SHA-256 do dump com o manifesto (arquivo corrompido = para antes de mexer no banco);
   - recria o banco com o charset/collation da origem;
   - importa o dump;
   - conta as linhas de cada tabela e compara com o manifesto.
5. Saída esperada:

```
[restore] OK: 100 tabelas, todas com a mesma quantidade de linhas do backup.
```

**Opções:** `-Database umbra_eternum_teste` (restaurar com outro nome, ex.: para testar sem tocar no real), `-Force` (sem a pergunta de confirmação; só em automação), mais `-DbHost`, `-Port`, `-User`, `-Password` e `-MySqlBin`.

Código de saída: 0 = OK; 2 = restaurou, mas há tabela faltando ou linhas diferentes (listadas em amarelo/vermelho).

## 4) MySQL × MariaDB

O dump é do MySQL 8. Restaurar num **MariaDB** (ex.: o `wampmariadb64`) funciona na maioria dos casos, mas:
- a collation `utf8mb4_0900_ai_ci` não existe no MariaDB; o script troca a do banco para `utf8mb4_unicode_ci` e avisa, porém tabelas criadas com 0900 no dump podem falhar;
- prefira MySQL 8 nas duas pontas.

## 5) Schema no git

Depois de rodar migrations novas, regere o schema e commite junto:

```powershell
.\scripts_main\db\backup_database.ps1 -SchemaOnly
```

Serve para ver no diff o que mudou na estrutura e como referência numa instalação limpa (sem dados). Para **migrar dados**, use sempre o `.zip`.

---

## 6) QA

| Cenário | Esperado |
|---|---|
| Backup com a zone parada | `.zip` em `backups\db`, contagem de tabelas e linhas no fim |
| Restaurar em `-Database umbra_eternum_teste` | "OK: N tabelas, todas com a mesma quantidade de linhas" |
| Restaurar sobre um banco existente | Pede para digitar o nome; resposta errada cancela sem mexer em nada |
| `.zip` corrompido/alterado | Para com "SHA-256 diferente" antes de apagar o banco |
| 11 backups com `-Keep 10` | O mais antigo é apagado |
| Zone e PHP após restaurar | Login, lista de personagens, inventário e entrada na zone funcionando |

Validado em 2026-12-05: backup de 100 tabelas / 10.698 linhas, restaurado em base de teste com as mesmas contagens, 7 procedures e 7 triggers.

## 7) Troubleshooting

| Sintoma | Causa provável | Ação |
|---|---|---|
| "mysqldump.exe/mysql.exe não encontrados" | MySQL instalado em outro caminho | `-MySqlBin "C:\...\bin"` |
| "Access denied for user" | Senha ou usuário errados | Conferir a senha; `-User` se não for root |
| "Banco 'umbra_eternum' não existe" | Nome errado ou outro servidor | `-Database` / `-DbHost` / `-Port` |
| `.bat` fecha sem mostrar nada | Política de execução ou caminho com acento | Rodar o `.ps1` direto no PowerShell para ver o erro |
| Linhas diferentes após restaurar | Backup feito com a zone gravando | Refazer o backup com a zone parada |
| Erro de DEFINER ao importar | Usuário `root@localhost` não existe no destino | Criar o usuário ou restaurar como root |
| Erro de collation `0900` | Destino é MariaDB | Usar MySQL 8 no destino (seção 4) |

## 8) Referência

- `scripts_main/db/backup_database.ps1` — dump, manifesto, `.zip`, retenção, `-SchemaOnly`.
- `scripts_main/db/restore_database.ps1` — SHA-256, recriação do banco, importação, conferência.
- `scripts_main/db/_db_common.ps1` — localizar o MySQL, senha, option file temporário, contagem de linhas.
- Script antigo só para o Proxmox: `scripts_main/proxmox/export_local_db.ps1` (sem mudança).

**Fim do guia.**
