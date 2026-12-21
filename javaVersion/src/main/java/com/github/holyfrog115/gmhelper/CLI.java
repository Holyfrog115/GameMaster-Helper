package com.github.holyfrog115.gmhelper;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.DamageType;
import com.github.holyfrog115.gmhelper.service.CombatDifficulty;
import com.github.holyfrog115.gmhelper.service.GameSession;
import com.github.holyfrog115.gmhelper.utils.ConsoleUI;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Scanner;
import java.util.TreeMap;
import java.util.function.Function;

public class CLI {
    private record CommandEntry(String usage, String description, Function<List<String>, String> handler) {
    }

    private final GameSession session;
    private final Map<String, CommandEntry> commands = new TreeMap<>(String.CASE_INSENSITIVE_ORDER);
    private final Map<String, String> aliases = new TreeMap<>(String.CASE_INSENSITIVE_ORDER);
    private boolean running = false;
    private Scanner scanner;

    public CLI(GameSession session) {
        this.session = session;
        registerCommands();
    }

    private static List<String> tokenize(String line) {
        List<String> tokens = new ArrayList<>();
        StringBuilder current = new StringBuilder();
        boolean inQuotes = false;

        for (int i = 0; i < line.length(); i++) {
            char ch = line.charAt(i);
            if (ch == '"') {
                inQuotes = !inQuotes;
                continue;
            }
            if (!inQuotes && (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')) {
                if (!current.isEmpty()) {
                    tokens.add(current.toString());
                    current.setLength(0);
                }
            } else {
                current.append(ch);
            }
        }

        if (inQuotes) {
            throw new InvalidStatException("Незакрытая кавычка в строке команды.");
        }
        if (!current.isEmpty()) {
            tokens.add(current.toString());
        }
        return tokens;
    }

    private String formatAliases(String targetKey) {
        String targetLower = targetKey.toLowerCase(Locale.ROOT);
        StringBuilder result = new StringBuilder();
        for (Map.Entry<String, String> entry : aliases.entrySet()) {
            if (entry.getValue().toLowerCase(Locale.ROOT).equals(targetLower)) {
                if (!result.isEmpty()) {
                    result.append(", ");
                }
                result.append(entry.getKey());
            }
        }
        return result.toString();
    }

    private void appendHelpGroup(StringBuilder sb, String title, String... keys) {
        sb.append(ConsoleUI.BOLD).append(ConsoleUI.CYAN)
                .append("\n[").append(title).append("]").append(ConsoleUI.RESET).append("\n");
        for (String key : keys) {
            CommandEntry entry = commands.get(key);
            if (entry != null) {
                String aliasStr = formatAliases(key);
                sb.append("  ").append(ConsoleUI.YELLOW).append(entry.usage()).append(ConsoleUI.RESET);
                if (!aliasStr.isEmpty()) {
                    sb.append(ConsoleUI.DIM).append("  (сокращение: ").append(aliasStr).append(")")
                            .append(ConsoleUI.RESET);
                }
                sb.append("\n      ").append(entry.description()).append("\n");
            }
        }
    }

    private String formatHelp() {
        StringBuilder sb = new StringBuilder();
        sb.append(ConsoleUI.BOLD).append("Доступные команды ведущего игры:").append(ConsoleUI.RESET);

        appendHelpGroup(sb, "Отряд",
                "loadDemo", "createParty", "addHero", "removeHero", "clearParty", "party", "revive");
        appendHelpGroup(sb, "Подготовка боя",
                "bestiary", "generateEncounter", "simulate", "enemies", "addEnemy",
                "addCustomEnemy", "removeEnemy", "clearEnemies");
        appendHelpGroup(sb, "Бой",
                "startBattle", "status", "abilities", "use", "nextTurn", "deathSave",
                "condition", "damage", "heal", "extremes", "log", "endBattle");
        appendHelpGroup(sb, "Общее", "help", "exit");

        return sb.toString();
    }

    private void registerAlias(String alias, String target) {
        aliases.put(alias, target);
    }

    private void registerCommands() {
        commands.put("help", new CommandEntry(
                "help", "Показать список всех команд и формат аргументов",
                args -> formatHelp()));

        commands.put("loadDemo", new CommandEntry(
                "loadDemo", "Быстро создать готовый отряд из 3 героев для демонстрации",
                args -> session.loadDemoPreset()));

        commands.put("createParty", new CommandEntry(
                "createParty <название>", "Создать новый отряд искателей приключений",
                args -> {
                    if (args.size() < 2) {
                        throw new InvalidStatException("Использование: createParty <название>");
                    }
                    return session.createParty(args.get(1));
                }));

        commands.put("addHero", new CommandEntry(
                "addHero <имя> <класс> <уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]",
                "Добавить персонажа игрока в отряд (без аргументов - пошаговый диалог)",
                args -> {
                    if (args.size() == 1) {
                        return runAddHeroDialog();
                    }
                    if (args.size() < 5) {
                        throw new InvalidStatException(
                                "Использование: addHero (диалог) или addHero <имя> <класс> "
                                        + "<уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]");
                    }
                    int level = Integer.parseInt(args.get(3));
                    int maxHp = Integer.parseInt(args.get(4));
                    int ac = (args.size() >= 6) ? Integer.parseInt(args.get(5)) : 12;

                    if (args.size() >= 12) {
                        return session.addHero(
                                args.get(1), args.get(2), level, maxHp, ac,
                                Integer.parseInt(args.get(6)), Integer.parseInt(args.get(7)),
                                Integer.parseInt(args.get(8)), Integer.parseInt(args.get(9)),
                                Integer.parseInt(args.get(10)), Integer.parseInt(args.get(11)));
                    }
                    return session.addHero(args.get(1), args.get(2), level, maxHp, ac);
                }));

        commands.put("removeHero", new CommandEntry(
                "removeHero <имя>", "Удалить персонажа из отряда",
                args -> {
                    if (args.size() < 2) {
                        throw new InvalidStatException("Использование: removeHero <имя>");
                    }
                    return session.removeHero(args.get(1));
                }));

        commands.put("clearParty", new CommandEntry(
                "clearParty", "Полностью очистить состав текущего отряда игроков",
                args -> session.clearParty()));

        commands.put("party", new CommandEntry(
                "party", "Показать состав и состояние отряда",
                args -> session.getPartySummary()));

        commands.put("bestiary", new CommandEntry(
                "bestiary", "Показать каталог доступных противников в бестиарии",
                args -> session.getBestiarySummary()));

        commands.put("generateEncounter", new CommandEntry(
                "generateEncounter <easy|medium|hard|deadly>",
                "Подобрать противников под силу отряда и оценить шанс победы",
                args -> {
                    if (args.size() < 2) {
                        throw new InvalidStatException("Использование: generateEncounter <easy|medium|hard|deadly>");
                    }
                    CombatDifficulty diff = CombatDifficulty.parse(args.get(1));
                    return session.generateEncounter(diff);
                }));

        commands.put("simulate", new CommandEntry(
                "simulate", "Повторно запустить симуляцию боя для текущего состава противников",
                args -> session.simulateEncounter()));

        commands.put("addEnemy", new CommandEntry(
                "addEnemy [ключ_бестиария] [имя] [инициатива]",
                "Без аргументов — создать врага в бестиарии (диалог); с ключом - добавить врага из бестиария в бой",
                args -> {
                    if (args.size() == 1) {
                        return runAddEnemyDialog();
                    }
                    String customName = (args.size() >= 3) ? args.get(2) : "";
                    int customInit = (args.size() >= 4) ? Integer.parseInt(args.get(3)) : -1;
                    return session.addEnemyFromBestiary(args.get(1).toLowerCase(Locale.ROOT), customName, customInit);
                }));

        commands.put("enemies", new CommandEntry(
                "enemies", "Показать текущий список подготовленных противников",
                args -> session.getPreparedEnemiesSummary()));

        commands.put("addCustomEnemy", new CommandEntry(
                "addCustomEnemy <имя> <максHP> <КЗ> <CR> <XP> [тип] [кости_урона] [тип_урона] [инициатива]",
                "Создать и добавить произвольного противника в подготовку или в активный бой",
                args -> {
                    if (args.size() < 6) {
                        throw new InvalidStatException(
                                "Использование: addCustomEnemy <имя> <максHP> <КЗ> <CR> <XP> "
                                        + "[тип] [кости_урона] [тип_урона] [инициатива]");
                    }
                    int maxHp = Integer.parseInt(args.get(2));
                    int ac = Integer.parseInt(args.get(3));
                    double cr = Double.parseDouble(args.get(4));
                    int xp = Integer.parseInt(args.get(5));
                    String type = (args.size() >= 7) ? args.get(6) : "Монстр";
                    String dice = (args.size() >= 8) ? args.get(7) : "1d8";
                    DamageType dmgType = (args.size() >= 9) ? DamageType.parse(args.get(8)) : DamageType.SLASHING;
                    int customInit = (args.size() >= 10) ? Integer.parseInt(args.get(9)) : -1;

                    return session.addCustomEnemy(args.get(1), maxHp, ac, cr, xp, type, dice, dmgType, customInit);
                }));

        commands.put("removeEnemy", new CommandEntry(
                "removeEnemy <имя>", "Удалить одного противника из списка подготовки перед боем",
                args -> {
                    if (args.size() < 2) {
                        throw new InvalidStatException("Использование: removeEnemy <имя>");
                    }
                    return session.removePreparedEnemy(args.get(1));
                }));

        commands.put("clearEnemies", new CommandEntry(
                "clearEnemies", "Полностью очистить список подготовленных противников",
                args -> session.clearPreparedEnemies()));

        commands.put("startBattle", new CommandEntry(
                "startBattle [название_битвы]", "Начать пошаговое боевое столкновение",
                args -> {
                    String title = (args.size() >= 2) ? args.get(1) : "Боевое столкновение";
                    return session.startBattle(title);
                }));

        commands.put("status", new CommandEntry(
                "status", "Показать очередь инициативы и текущее состояние участников",
                args -> session.getBattleStatus()));

        commands.put("abilities", new CommandEntry(
                "abilities", "Показать список способностей текущего активного существа",
                args -> session.getCurrentActorAbilities()));

        commands.put("use", new CommandEntry(
                "use <номер_способности> <номер_или_имя_цели>",
                "Применить способность активного существа на цель (по номеру из status или по имени)",
                args -> {
                    if (args.size() < 3) {
                        throw new InvalidStatException(
                                "Использование: use <номер_способности> <номер_или_имя_цели>");
                    }
                    int idx = Integer.parseInt(args.get(1));
                    return session.useCurrentActorAbility(idx, args.get(2));
                }));

        commands.put("deathSave", new CommandEntry(
                "deathSave", "Совершить спасбросок от смерти для активного персонажа с 0 HP",
                args -> session.rollCurrentActorDeathSave()));

        commands.put("condition", new CommandEntry(
                "condition <номер_или_имя_цели> <название> <раунды> [блокирует_действия: 0|1]",
                "Наложить временное состояние на участника боя",
                args -> {
                    if (args.size() < 4) {
                        throw new InvalidStatException(
                                "Использование: condition <номер_или_имя_цели> <название> <раунды> [блокирует_действия: 0|1]");
                    }
                    int rounds = Integer.parseInt(args.get(3));
                    boolean blocked = (args.size() >= 5) && (Integer.parseInt(args.get(4)) != 0);
                    return session.applyCondition(args.get(1), args.get(2), rounds, blocked);
                }));

        commands.put("nextTurn", new CommandEntry(
                "nextTurn", "Завершить ход текущего существа и передать ход следующему",
                args -> session.nextTurn()));

        commands.put("extremes", new CommandEntry(
                "extremes", "Показать участников с минимальным и максимальным текущим здоровьем",
                args -> session.getBattleExtremes()));

        commands.put("log", new CommandEntry(
                "log", "Показать журнал последних событий боя",
                args -> session.getCombatLog()));

        commands.put("revive", new CommandEntry(
                "revive [имя_персонажа]", "Воскресить конкретного персонажа или весь отряд (по умолчанию 1 HP)",
                args -> (args.size() >= 2) ? session.reviveHero(args.get(1), 1) : session.reviveAll(1)));

        commands.put("endBattle", new CommandEntry(
                "endBattle", "Принудительно завершить текущее боевое столкновение",
                args -> session.endBattle()));

        commands.put("exit", new CommandEntry(
                "exit", "Выйти из программы",
                args -> {
                    running = false;
                    return "Завершение работы помощника ведущего игры.";
                }));

        commands.put("damage", new CommandEntry(
                "damage <номер_или_имя_цели> <урон> [тип_урона]",
                "Нанести прямой урон цели от лица ведущего (в бою или вне боя)",
                args -> {
                    if (args.size() < 3) {
                        throw new InvalidStatException(
                                "Использование: damage <номер_или_имя_цели> <урон> [тип_урона]");
                    }
                    int amount = Integer.parseInt(args.get(2));
                    DamageType dmgType = (args.size() >= 4)
                            ? DamageType.parse(args.get(3))
                            : DamageType.BLUDGEONING;
                    return session.applyDirectDamage(args.get(1), amount, dmgType);
                }));

        commands.put("heal", new CommandEntry(
                "heal <номер_или_имя_цели> <значение>",
                "Исцелить цель от лица ведущего (в бою или вне боя)",
                args -> {
                    if (args.size() < 3) {
                        throw new InvalidStatException("Использование: heal <номер_или_имя_цели> <значение>");
                    }
                    int amount = Integer.parseInt(args.get(2));
                    return session.applyDirectHeal(args.get(1), amount);
                }));

        registerAlias("s", "status");
        registerAlias("a", "abilities");
        registerAlias("u", "use");
        registerAlias("n", "nextTurn");
        registerAlias("d", "damage");
        registerAlias("h", "heal");
        registerAlias("ds", "deathSave");
        registerAlias("sb", "startBattle");
        registerAlias("eb", "endBattle");
        registerAlias("ge", "generateEncounter");
        registerAlias("p", "party");
        registerAlias("cp", "clearParty");
        registerAlias("ce", "clearEnemies");
        registerAlias("b", "bestiary");
        registerAlias("e", "enemies");
        registerAlias("q", "exit");
    }

    public void run() {
        running = true;
        System.out.println("--- Помощник ведущего игры ---");
        System.out.println("Введите \"help\" для просмотра команд или \"loadDemo\" для быстрого старта.\n");

        try (Scanner sc = new Scanner(System.in, StandardCharsets.UTF_8)) {
            this.scanner = sc;
            while (running) {
                System.out.print(session.getPrompt());
                if (!scanner.hasNextLine()) {
                    break;
                }
                String line = scanner.nextLine();

                try {
                    List<String> tokens = tokenize(line);
                    if (tokens.isEmpty()) {
                        continue;
                    }

                    String cmdName = aliases.getOrDefault(tokens.get(0), tokens.get(0));
                    CommandEntry entry = commands.get(cmdName);
                    if (entry == null) {
                        System.out.println(ConsoleUI.RED + "Неизвестная команда: \"" + tokens.get(0)
                                + "\". Введите \"help\"." + ConsoleUI.RESET + "\n");
                        continue;
                    }

                    String output = entry.handler().apply(tokens);
                    if (output != null && !output.isEmpty()) {
                        System.out.println(output + "\n");
                    }
                } catch (GameRuleException ex) {
                    System.out.println("[Нарушение правила] " + ex.getMessage() + "\n");
                } catch (InvalidStatException ex) {
                    System.out.println("[Ошибка параметров] " + ex.getMessage() + "\n");
                } catch (NumberFormatException ex) {
                    System.out.println("[Ошибка ввода] Ожидалось корректное числовое значение аргумента.\n");
                } catch (Exception ex) {
                    System.out.println("[Ошибка] " + ex.getMessage() + "\n");
                }
            }
        } finally {
            this.scanner = null;
        }
    }

    private static boolean isCancelCommand(String text) {
        String lowered = text.toLowerCase(Locale.ROOT);
        return lowered.equals("отмена") || lowered.equals("cancel");
    }

    private String promptString(String label, String defaultValue, boolean allowEmpty) {
        while (true) {
            System.out.print("  " + label);
            if (defaultValue != null && !defaultValue.isEmpty()) {
                System.out.print(ConsoleUI.DIM + " [по умолчанию: " + defaultValue + "]" + ConsoleUI.RESET);
            } else if (allowEmpty) {
                System.out.print(ConsoleUI.DIM + " [Enter - пропустить]" + ConsoleUI.RESET);
            }
            System.out.print(": ");

            if (scanner == null || !scanner.hasNextLine()) {
                return null;
            }

            String value = scanner.nextLine().trim();
            if (isCancelCommand(value)) {
                return null;
            }
            if (value.isEmpty()) {
                if (defaultValue != null && !defaultValue.isEmpty()) {
                    return defaultValue;
                }
                if (allowEmpty) {
                    return "";
                }
                System.out.println(ConsoleUI.RED + "  Поле не может быть пустым." + ConsoleUI.RESET);
                continue;
            }
            return value;
        }
    }

    private String promptString(String label) {
        return promptString(label, "", false);
    }

    private String promptString(String label, String defaultValue) {
        return promptString(label, defaultValue, false);
    }

    private Integer promptInt(String label, Integer defaultValue, int minVal, int maxVal) {
        while (true) {
            System.out.print("  " + label);
            if (defaultValue != null) {
                System.out.print(ConsoleUI.DIM + " [по умолчанию: " + defaultValue + "]" + ConsoleUI.RESET);
            }
            System.out.print(": ");

            if (scanner == null || !scanner.hasNextLine()) {
                return null;
            }

            String value = scanner.nextLine().trim();
            if (isCancelCommand(value)) {
                return null;
            }
            if (value.isEmpty() && defaultValue != null) {
                return defaultValue;
            }

            try {
                int parsed = Integer.parseInt(value);
                if (parsed < minVal || parsed > maxVal) {
                    System.out.println(ConsoleUI.RED + "  Введите число от " + minVal + " до " + maxVal + "."
                            + ConsoleUI.RESET);
                    continue;
                }
                return parsed;
            } catch (NumberFormatException ex) {
                System.out.println(ConsoleUI.RED + "  Ожидалось целое число." + ConsoleUI.RESET);
            }
        }
    }

    private Double promptDouble(String label, Double defaultValue, double minVal, double maxVal) {
        while (true) {
            System.out.print("  " + label);
            if (defaultValue != null) {
                System.out.print(ConsoleUI.DIM + " [по умолчанию: " + defaultValue + "]" + ConsoleUI.RESET);
            }
            System.out.print(": ");

            if (scanner == null || !scanner.hasNextLine()) {
                return null;
            }

            String value = scanner.nextLine().trim();
            if (isCancelCommand(value)) {
                return null;
            }
            if (value.isEmpty() && defaultValue != null) {
                return defaultValue;
            }

            try {
                double parsed = Double.parseDouble(value);
                if (parsed < minVal || parsed > maxVal) {
                    System.out.println(ConsoleUI.RED + "  Введите число от " + minVal + " до " + maxVal + "."
                            + ConsoleUI.RESET);
                    continue;
                }
                return parsed;
            } catch (NumberFormatException ex) {
                System.out.println(ConsoleUI.RED + "  Ожидалось число (например, 0.5 или 2)." + ConsoleUI.RESET);
            }
        }
    }

    private String runAddHeroDialog() {
        if (session.isBattleActive()) {
            throw new GameRuleException("Нельзя изменять состав отряда во время активного боя.");
        }

        System.out.println(ConsoleUI.BOLD + ConsoleUI.CYAN + "\n=== Создание персонажа игрока ===" + ConsoleUI.RESET
                + ConsoleUI.DIM + " (введите \"отмена\" для выхода)" + ConsoleUI.RESET);

        String name = promptString("Имя персонажа");
        if (name == null) {
            return "Создание персонажа отменено.";
        }

        String heroClass = promptString("Класс (Воин / Варвар / Жрец / Маг / Плут)", "Воин");
        if (heroClass == null) {
            return "Создание персонажа отменено.";
        }

        Integer level = promptInt("Уровень (1–20)", 1, 1, 20);
        if (level == null) {
            return "Создание персонажа отменено.";
        }

        Integer maxHp = promptInt("Максимальное здоровье (HP)", 12, 1, 999);
        if (maxHp == null) {
            return "Создание персонажа отменено.";
        }

        Integer ac = promptInt("Класс защиты (КЗ)", 12, 1, 30);
        if (ac == null) {
            return "Создание персонажа отменено.";
        }

        String customStats = promptString("Задать характеристики вручную? (y/n)", "n");
        if (customStats == null) {
            return "Создание персонажа отменено.";
        }

        String ans = customStats.toLowerCase(Locale.ROOT);
        if (ans.equals("д") || ans.equals("да") || ans.equals("y") || ans.equals("yes")) {
            Integer str = promptInt("Сила (СИЛ, 1–20)", 12, 1, 20);
            Integer dex = (str != null) ? promptInt("Ловкость (ЛОВ, 1–20)", 12, 1, 20) : null;
            Integer con = (dex != null) ? promptInt("Телосложение (ТЕЛ, 1–20)", 12, 1, 20) : null;
            Integer intel = (con != null) ? promptInt("Интеллект (ИНТ, 1–20)", 10, 1, 20) : null;
            Integer wis = (intel != null) ? promptInt("Мудрость (МУД, 1–20)", 10, 1, 20) : null;
            Integer cha = (wis != null) ? promptInt("Харизма (ХАР, 1–20)", 10, 1, 20) : null;

            if (cha == null) {
                return "Создание персонажа отменено.";
            }
            return session.addHero(name, heroClass, level, maxHp, ac, str, dex, con, intel, wis, cha);
        }

        return session.addHero(name, heroClass, level, maxHp, ac);
    }

    private String runAddEnemyDialog() {
        System.out.println(ConsoleUI.BOLD + ConsoleUI.CYAN
                + "\n=== Создание противника и добавление в бестиарий ===" + ConsoleUI.RESET
                + ConsoleUI.DIM + " (введите \"отмена\" для выхода)" + ConsoleUI.RESET);

        String key;
        while (true) {
            String inputKey = promptString("Ключ для бестиария (латиницей, например, dark_knight)");
            if (inputKey == null) {
                return "Создание противника отменено.";
            }
            String normalized = inputKey.toLowerCase(Locale.ROOT);
            if (session.hasBestiaryKey(normalized)) {
                System.out.println(ConsoleUI.RED + "  Ключ \"" + normalized + "\" уже занят. Выберите другой."
                        + ConsoleUI.RESET);
                continue;
            }
            key = normalized;
            break;
        }

        String name = promptString("Название существа (например, Темный рыцарь)");
        if (name == null) {
            return "Создание противника отменено.";
        }

        String type = promptString("Тип существа (Гуманоид / Нежить / Зверь / Монстр / ...)", "Монстр");
        Integer maxHp = (type != null) ? promptInt("Максимальное здоровье (HP)", 25, 1, 2000) : null;
        Integer ac = (maxHp != null) ? promptInt("Класс защиты (КЗ)", 13, 1, 30) : null;
        Double cr = (ac != null) ? promptDouble("Уровень опасности (CR)", 1.0, 0.0, 30.0) : null;
        Integer xp = (cr != null) ? promptInt("Награда в опыте (XP)", 200, 0, 100000) : null;
        if (xp == null) {
            return "Создание противника отменено.";
        }

        String attackName = promptString("Название основной атаки", "Удар");
        if (attackName == null) {
            return "Создание противника отменено.";
        }

        String attackDice;
        while (true) {
            String inputDice = promptString("Кости урона (например, 1d8 или 2d6+3)", "1d8");
            if (inputDice == null) {
                return "Создание противника отменено.";
            }
            try {
                DiceUtils.rollDiceFormula(inputDice);
                attackDice = inputDice;
                break;
            } catch (InvalidStatException ex) {
                System.out.println(ConsoleUI.RED + "  " + ex.getMessage() + ConsoleUI.RESET);
            }
        }

        DamageType dmgType;
        while (true) {
            String rawType = promptString("Тип урона (рубящий / колющий / дробящий / огонь / холод / ...)", "рубящий");
            if (rawType == null) {
                return "Создание противника отменено.";
            }
            try {
                dmgType = DamageType.parse(rawType);
                break;
            } catch (InvalidStatException ex) {
                System.out.println(ConsoleUI.RED + "  " + ex.getMessage() + ConsoleUI.RESET);
            }
        }

        String attackStat = promptString("Характеристика атаки (str / dex / con / int / wis / cha)", "str");
        if (attackStat == null) {
            return "Создание противника отменено.";
        }

        int str = 10, dex = 10, con = 10, intel = 10, wis = 10, cha = 10;
        String customStats = promptString("Задать характеристики вручную? (y/n)", "n");
        if (customStats == null) {
            return "Создание противника отменено.";
        }

        String statsAns = customStats.toLowerCase(Locale.ROOT);
        if (statsAns.equals("д") || statsAns.equals("да") || statsAns.equals("y") || statsAns.equals("yes")) {
            Integer s = promptInt("Сила (СИЛ, 1–20)", 10, 1, 20);
            Integer d = (s != null) ? promptInt("Ловкость (ЛОВ, 1–20)", 10, 1, 20) : null;
            Integer c = (d != null) ? promptInt("Телосложение (ТЕЛ, 1–20)", 10, 1, 20) : null;
            Integer i = (c != null) ? promptInt("Интеллект (ИНТ, 1–20)", 10, 1, 20) : null;
            Integer w = (i != null) ? promptInt("Мудрость (МУД, 1–20)", 10, 1, 20) : null;
            Integer h = (w != null) ? promptInt("Харизма (ХАР, 1–20)", 10, 1, 20) : null;
            if (h == null) {
                return "Создание противника отменено.";
            }
            str = s;
            dex = d;
            con = c;
            intel = i;
            wis = w;
            cha = h;
        }

        String result = session.registerBestiaryEnemy(
                key, name, type, maxHp, ac, cr, xp, attackName, attackDice, dmgType,
                attackStat.toLowerCase(Locale.ROOT), str, dex, con, intel, wis, cha);

        String spawnNow = promptString("Добавить этого противника сразу в текущее столкновение? (y/n)", "n");
        if (spawnNow != null) {
            String spawnAns = spawnNow.toLowerCase(Locale.ROOT);
            if (spawnAns.equals("д") || spawnAns.equals("да") || spawnAns.equals("y") || spawnAns.equals("yes")) {
                result += "\n" + session.addEnemyFromBestiary(key, "", -1);
            }
        }

        return result;
    }
}