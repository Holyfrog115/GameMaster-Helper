package com.github.holyfrog115.gmhelper;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.DamageType;
import com.github.holyfrog115.gmhelper.service.CombatDifficulty;
import com.github.holyfrog115.gmhelper.service.GameSession;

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
    private boolean running = false;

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

    private String formatHelp() {
        StringBuilder sb = new StringBuilder("Доступные команды ведущего игры:\n");
        for (CommandEntry entry : commands.values()) {
            sb.append(" - ").append(entry.usage())
                    .append("\n      ").append(entry.description()).append("\n");
        }
        return sb.toString();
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
                "Добавить персонажа игрока в отряд",
                args -> {
                    if (args.size() < 5) {
                        throw new InvalidStatException(
                                "Использование: addHero <имя> <класс> <уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]");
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
                "addEnemy <ключ_бестиария> [имя] [инициатива]",
                "Добавить противника из бестиария в подготовку или как подкрепление в активный бой",
                args -> {
                    if (args.size() < 2) {
                        throw new InvalidStatException(
                                "Использование: addEnemy <ключ_бестиария> [имя] [инициатива]");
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
    }

    public void run() {
        running = true;
        System.out.println("--- Помощник ведущего игры ---");
        System.out.println("Введите \"help\" для просмотра команд или \"loadDemo\" для быстрого старта.\n");

        try (Scanner scanner = new Scanner(System.in, StandardCharsets.UTF_8)) {
            while (running) {
                System.out.print("> ");
                if (!scanner.hasNextLine()) {
                    break;
                }
                String line = scanner.nextLine();

                try {
                    List<String> tokens = tokenize(line);
                    if (tokens.isEmpty()) {
                        continue;
                    }

                    CommandEntry entry = commands.get(tokens.get(0));
                    if (entry == null) {
                        System.out.println("Неизвестная команда: \"" + tokens.get(0) + "\". Введите \"help\".\n");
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
        }
    }
}