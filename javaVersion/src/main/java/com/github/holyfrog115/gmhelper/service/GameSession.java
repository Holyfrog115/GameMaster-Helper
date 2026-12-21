package com.github.holyfrog115.gmhelper.service;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.Ability;
import com.github.holyfrog115.gmhelper.model.ActionResult;
import com.github.holyfrog115.gmhelper.model.AttackAbility;
import com.github.holyfrog115.gmhelper.model.BaseCreature;
import com.github.holyfrog115.gmhelper.model.Coins;
import com.github.holyfrog115.gmhelper.model.Condition;
import com.github.holyfrog115.gmhelper.model.DamageType;
import com.github.holyfrog115.gmhelper.model.EnemyCreature;
import com.github.holyfrog115.gmhelper.model.HealAbility;
import com.github.holyfrog115.gmhelper.model.ImmunityDamagePolicy;
import com.github.holyfrog115.gmhelper.model.Party;
import com.github.holyfrog115.gmhelper.model.PlayerCharacter;
import com.github.holyfrog115.gmhelper.model.ResistanceDamagePolicy;
import com.github.holyfrog115.gmhelper.model.Reward;
import com.github.holyfrog115.gmhelper.model.TurnTracker;
import com.github.holyfrog115.gmhelper.model.VulnerabilityDamagePolicy;
import com.github.holyfrog115.gmhelper.repository.Bestiary;
import com.github.holyfrog115.gmhelper.utils.ConsoleUI;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public class GameSession {
    private Party party;
    private final Bestiary bestiary;
    private List<EnemyCreature> preparedEnemies;
    private final TurnTracker<BaseCreature> tracker;
    private final EncounterGenerator encounterGenerator;
    private final LootGenerator lootGenerator;
    private final List<Reward> pendingRewards;

    public GameSession() {
        this.party = new Party("Отряд искателей приключений");
        this.bestiary = new Bestiary();
        this.preparedEnemies = new ArrayList<>();
        this.tracker = new TurnTracker<>("Боевое столкновение", 30);
        this.encounterGenerator = new EncounterGenerator(1000);
        this.lootGenerator = new LootGenerator();
        this.pendingRewards = new ArrayList<>();
        initializeDefaultBestiary();
    }

    private void initializeDefaultBestiary() {
        // 1. Кобольд
        EnemyCreature kobold = new EnemyCreature(
                7, 15, 9, 8, 7, 8, "Кобольд", 5, 0.125, 25, "Гуманоид", 12);
        kobold.addAbility(new AttackAbility("Кинжал", "1d4", DamageType.PIERCING, "dex", true));
        kobold.addAbility(new AttackAbility("Праща", "1d4", DamageType.BLUDGEONING, "dex", true));
        bestiary.register("kobold", kobold);

        // 2. Разбойник
        EnemyCreature bandit = new EnemyCreature(
                11, 12, 12, 10, 10, 10, "Разбойник", 11, 0.125, 25, "Гуманоид", 12);
        bandit.addAbility(new AttackAbility("Ятаган", "1d6", DamageType.SLASHING, "dex", true));
        bandit.addAbility(new AttackAbility("Легкий арбалет", "1d8", DamageType.PIERCING, "dex", true));
        bestiary.register("bandit", bandit);

        // 3. Гоблин
        EnemyCreature goblin = new EnemyCreature(
                8, 14, 10, 10, 8, 8, "Гоблин", 7, 0.25, 50, "Гуманоид", 13);
        goblin.addAbility(new AttackAbility("Ятаган", "1d6", DamageType.SLASHING, "dex", true));
        goblin.addAbility(new AttackAbility("Короткий лук", "1d6", DamageType.PIERCING, "dex", true));
        bestiary.register("goblin", goblin);

        // 4. Скелет
        EnemyCreature skeleton = new EnemyCreature(
                10, 14, 15, 6, 8, 5, "Скелет", 13, 0.25, 50, "Нежить", 13);
        skeleton.setDamagePolicy(DamageType.BLUDGEONING, new VulnerabilityDamagePolicy());
        skeleton.setDamagePolicy(DamageType.POISON, new ImmunityDamagePolicy());
        skeleton.addAbility(new AttackAbility("Короткий меч", "1d6", DamageType.PIERCING, "dex", true));
        skeleton.addAbility(new AttackAbility("Короткий лук", "1d6", DamageType.PIERCING, "dex", true));
        bestiary.register("skeleton", skeleton);

        // 5. Зомби
        EnemyCreature zombie = new EnemyCreature(
                13, 6, 16, 3, 6, 5, "Зомби", 22, 0.25, 50, "Нежить", 8);
        zombie.setDamagePolicy(DamageType.POISON, new ImmunityDamagePolicy());
        zombie.addAbility(new AttackAbility("Тяжелый удар", "1d6", DamageType.BLUDGEONING, "str", true));
        bestiary.register("zombie", zombie);

        // 6. Орк
        EnemyCreature orc = new EnemyCreature(
                16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид", 13);
        orc.addAbility(new AttackAbility("Секира", "1d12", DamageType.SLASHING, "str", true));
        orc.addAbility(new AttackAbility("Метательное копье", "1d6", DamageType.PIERCING, "str", true));
        bestiary.register("orc", orc);

        // 7. Упырь
        EnemyCreature ghoul = new EnemyCreature(
                13, 15, 10, 7, 10, 6, "Упырь", 22, 1.0, 200, "Нежить", 12);
        ghoul.setDamagePolicy(DamageType.POISON, new ImmunityDamagePolicy());
        ghoul.addAbility(new AttackAbility("Укус", "2d6", DamageType.PIERCING, "str", true));
        ghoul.addAbility(new AttackAbility("Когти", "2d4", DamageType.SLASHING, "dex", true,
                new Condition("Паралич", 1, true)));
        bestiary.register("ghoul", ghoul);

        // 8. Гигантский паук
        EnemyCreature spider = new EnemyCreature(
                14, 16, 12, 2, 11, 4, "Гигантский паук", 26, 1.0, 200, "Зверь", 14);
        spider.addAbility(new AttackAbility("Ядовитый укус", "1d8", DamageType.PIERCING, "dex", true,
                new Condition("Отравлен", 2, false)));
        spider.addAbility(new AttackAbility("Кислотная паутина", "1d4", DamageType.ACID, "dex", "dex",
                false, new Condition("Опутан", 1, true), false));
        bestiary.register("spider", spider);

        // 9. Лютый волк
        EnemyCreature wolf = new EnemyCreature(
                17, 15, 15, 3, 12, 7, "Лютый волк", 37, 1.0, 200, "Зверь", 14);
        wolf.addAbility(new AttackAbility("Укус", "2d6", DamageType.PIERCING, "str", true,
                new Condition("Сбит с ног", 1, false)));
        bestiary.register("wolf", wolf);

        // 10. Фанатик культа
        EnemyCreature fanatic = new EnemyCreature(
                11, 14, 12, 10, 13, 14, "Фанатик культа", 33, 2.0, 450, "Гуманоид", 13);
        fanatic.addAbility(new AttackAbility("Нечестивый жар", "2d8", DamageType.NECROTIC, "wis", "wis",
                true, null, true));
        fanatic.addAbility(new AttackAbility("Кинжал", "1d4", DamageType.PIERCING, "dex", true));
        fanatic.addAbility(new HealAbility("Темное исцеление", "1d8", "wis", true));
        bestiary.register("cult_fanatic", fanatic);

        // 11. Огр
        EnemyCreature ogre = new EnemyCreature(
                19, 8, 16, 5, 7, 7, "Огр", 59, 2.0, 450, "Великан", 11);
        ogre.addAbility(new AttackAbility("Палица", "2d8", DamageType.BLUDGEONING, "str", true));
        ogre.addAbility(new AttackAbility("Метательное копье", "2d6", DamageType.PIERCING, "str", true));
        bestiary.register("ogre", ogre);

        // 12. Зимний волк
        EnemyCreature winterWolf = new EnemyCreature(
                18, 13, 14, 7, 12, 8, "Зимний волк", 75, 3.0, 700, "Монстр", 13);
        winterWolf.setDamagePolicy(DamageType.COLD, new ImmunityDamagePolicy());
        winterWolf.addAbility(new AttackAbility("Ледяной укус", "2d6", DamageType.PIERCING, "str", true,
                new Condition("Сбит с ног", 1, false)));
        winterWolf.addAbility(new AttackAbility("Морозное дыхание", "4d8", DamageType.COLD, "con", "dex",
                true, null, true));
        bestiary.register("winter_wolf", winterWolf);

        // 13. Совомед
        EnemyCreature owlbear = new EnemyCreature(
                20, 12, 17, 3, 12, 7, "Совомед", 59, 3.0, 700, "Монстр", 13);
        owlbear.addAbility(new AttackAbility("Когти", "2d8", DamageType.SLASHING, "str", true));
        owlbear.addAbility(new AttackAbility("Клюв", "1d10", DamageType.PIERCING, "str", true));
        bestiary.register("owlbear", owlbear);

        // 14. Призрак
        EnemyCreature ghost = new EnemyCreature(
                7, 13, 10, 10, 12, 17, "Призрак", 45, 4.0, 1100, "Нежить", 11);
        ghost.setDamagePolicy(DamageType.COLD, new ImmunityDamagePolicy());
        ghost.setDamagePolicy(DamageType.POISON, new ImmunityDamagePolicy());
        ghost.setDamagePolicy(DamageType.NECROTIC, new ImmunityDamagePolicy());
        ghost.setDamagePolicy(DamageType.SLASHING, new ResistanceDamagePolicy());
        ghost.setDamagePolicy(DamageType.PIERCING, new ResistanceDamagePolicy());
        ghost.setDamagePolicy(DamageType.BLUDGEONING, new ResistanceDamagePolicy());
        ghost.setDamagePolicy(DamageType.FIRE, new ResistanceDamagePolicy());
        ghost.setDamagePolicy(DamageType.ACID, new ResistanceDamagePolicy());
        ghost.setDamagePolicy(DamageType.LIGHTNING, new ResistanceDamagePolicy());
        ghost.setDamagePolicy(DamageType.THUNDER, new ResistanceDamagePolicy());
        ghost.addAbility(new AttackAbility("Увядающее касание", "4d6", DamageType.NECROTIC, "cha",
                false, null, false));
        ghost.addAbility(new AttackAbility("Пугающий вопль", "2d6", DamageType.PSYCHIC, "cha", "wis",
                false, new Condition("Испуган", 2, false), true));
        bestiary.register("ghost", ghost);

        // 15. Тролль
        EnemyCreature troll = new EnemyCreature(
                18, 13, 20, 7, 9, 7, "Тролль", 84, 5.0, 1800, "Великан", 15);
        troll.setDamagePolicy(DamageType.FIRE, new VulnerabilityDamagePolicy());
        troll.setDamagePolicy(DamageType.ACID, new VulnerabilityDamagePolicy());
        troll.addAbility(new AttackAbility("Когти", "2d6", DamageType.SLASHING, "str", true));
        troll.addAbility(new AttackAbility("Укус", "1d6", DamageType.PIERCING, "str", true));
        bestiary.register("troll", troll);

        // 16. Огненный элементаль
        EnemyCreature elemental = new EnemyCreature(
                10, 17, 16, 6, 10, 7, "Огненный элементаль", 102, 5.0, 1800, "Элементаль", 13);
        elemental.setDamagePolicy(DamageType.FIRE, new ImmunityDamagePolicy());
        elemental.setDamagePolicy(DamageType.POISON, new ImmunityDamagePolicy());
        elemental.setDamagePolicy(DamageType.SLASHING, new ResistanceDamagePolicy());
        elemental.setDamagePolicy(DamageType.PIERCING, new ResistanceDamagePolicy());
        elemental.setDamagePolicy(DamageType.BLUDGEONING, new ResistanceDamagePolicy());
        elemental.addAbility(new AttackAbility("Касание пламени", "2d6", DamageType.FIRE, "dex", true));
        bestiary.register("elemental", elemental);

        // 17. Молодой красный дракон
        EnemyCreature dragon = new EnemyCreature(
                20, 10, 20, 14, 11, 19, "Молодой красный дракон", 178, 10.0, 5900, "Дракон", 18);
        dragon.setDamagePolicy(DamageType.FIRE, new ImmunityDamagePolicy());
        dragon.addAbility(new AttackAbility("Укус", "2d10", DamageType.PIERCING, "str", true));
        dragon.addAbility(new AttackAbility("Когти", "2d6", DamageType.SLASHING, "str", true));
        dragon.addAbility(new AttackAbility("Огненное дыхание", "8d6", DamageType.FIRE, "con", "dex",
                true, null, true));
        bestiary.register("young_red_dragon", dragon);
    }

    private static void assignDefaultHeroAbilities(PlayerCharacter hero) {
        String cls = (hero.getCharacterClass() != null)
                ? hero.getCharacterClass().toLowerCase(Locale.ROOT)
                : "";

        switch (cls) {
            case "воин", "fighter" -> {
                hero.addAbility(new AttackAbility("Длинный меч", "1d8", DamageType.SLASHING, "str", true));
                hero.addAbility(new AttackAbility("Тяжелый арбалет", "1d10", DamageType.PIERCING, "dex", true));
                hero.addAbility(new AttackAbility("Удар щитом", "1d6", DamageType.BLUDGEONING, "str", true,
                        new Condition("Оглушен", 1, true)));
                hero.addAbility(new AttackAbility("Рассекающий выпад", "1d8", DamageType.SLASHING, "str", "dex",
                        false, null, false));
                hero.addAbility(new HealAbility("Второе дыхание", "1d10+3", "", false));
            }
            case "варвар", "barbarian" -> {
                hero.addAbility(new AttackAbility("Двуручный топор", "1d12", DamageType.SLASHING, "str", true));
                hero.addAbility(new AttackAbility("Метательное копье", "1d6", DamageType.PIERCING, "str", true));
                hero.addAbility(new AttackAbility("Оглушающий удар", "1d6", DamageType.BLUDGEONING, "str", true,
                        new Condition("Оглушен", 1, true)));
                hero.addAbility(new AttackAbility("Сокрушительный натиск", "2d6", DamageType.BLUDGEONING, "str",
                        "con", true, new Condition("Сбит с ног", 1, true), false));
                hero.addAbility(new AttackAbility("Яростный рев", "1d4", DamageType.THUNDER, "str", "wis",
                        false, new Condition("Испуган", 2, false), false));
            }
            case "жрец", "cleric" -> {
                hero.addAbility(new AttackAbility("Священное пламя", "1d8", DamageType.RADIANT, "wis", "dex",
                        false, null, false));
                hero.addAbility(new AttackAbility("Булава", "1d6", DamageType.BLUDGEONING, "str", true));
                hero.addAbility(new AttackAbility("Направляющий снаряд", "4d6", DamageType.RADIANT, "wis",
                        false, new Condition("Помечен светом", 1, false), true));
                hero.addAbility(new AttackAbility("Колокол мертвых", "1d12", DamageType.NECROTIC, "wis", "wis",
                        false, null, false));
                hero.addAbility(new HealAbility("Лечащее слово", "1d8", "wis", true));
                hero.addAbility(new HealAbility("Молитва исцеления", "2d8", "wis", true));
            }
            case "маг", "волшебник", "wizard" -> {
                hero.addAbility(new AttackAbility("Огненный снаряд", "1d10", DamageType.FIRE, "int",
                        false, null, false));
                hero.addAbility(new AttackAbility("Луч холода", "1d8", DamageType.COLD, "int",
                        false, new Condition("Замедлен", 1, false), false));
                hero.addAbility(new AttackAbility("Волна грома", "2d8", DamageType.THUNDER, "int", "con",
                        true, new Condition("Отброшен", 1, false), true));
                hero.addAbility(new AttackAbility("Огненный шар", "4d6", DamageType.FIRE, "int", "dex",
                        true, null, true));
            }
            case "плут", "rogue" -> {
                hero.addAbility(new AttackAbility("Рапира", "1d8", DamageType.PIERCING, "dex", true));
                hero.addAbility(new AttackAbility("Короткий лук", "1d6", DamageType.PIERCING, "dex", true));
                hero.addAbility(new AttackAbility("Скрытая атака", "3d6", DamageType.PIERCING, "dex", true));
                hero.addAbility(new AttackAbility("Отравленный кинжал", "1d4", DamageType.POISON, "dex",
                        true, new Condition("Отравлен", 2, false), false));
            }
            default -> {
                hero.addAbility(new AttackAbility("Атака оружием", "1d8", DamageType.SLASHING, "str", true));
                hero.addAbility(new AttackAbility("Бросок кинжала", "1d4", DamageType.PIERCING, "dex", true));
            }
        }
    }

    public String loadDemoPreset() {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя загружать демо-отряд во время активного боя.");
        }

        party = new Party("Демо-герои");
        preparedEnemies.clear();
        pendingRewards.clear();

        PlayerCharacter h1 = new PlayerCharacter(
                16, 12, 14, 10, 11, 12, "Робослав II", 3, 28, "Воин", 16);
        assignDefaultHeroAbilities(h1);

        PlayerCharacter h2 = new PlayerCharacter(
                17, 13, 16, 8, 10, 9, "Иван-Джон-Пьер", 3, 35, "Варвар", 14);
        assignDefaultHeroAbilities(h2);

        PlayerCharacter h3 = new PlayerCharacter(
                10, 12, 13, 12, 16, 14, "Нилбог", 3, 24, "Жрец", 15);
        assignDefaultHeroAbilities(h3);

        party.addCharacter(List.of(h1, h2, h3));
        return "Демонстрационный отряд загружен.\n" + party.formatParty();
    }

    public String createParty(String name) {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя пересоздавать отряд во время активного боя.");
        }
        if (name == null || name.isEmpty()) {
            throw new InvalidStatException("Название отряда не может быть пустым.");
        }
        party = new Party(name);
        return "Создан новый отряд: \"" + party.getName() + "\".";
    }

    public String addHero(String name, String characterClass, int level, int maxHp, int armorClass) {
        return addHero(name, characterClass, level, maxHp, armorClass, 12, 12, 12, 10, 10, 10);
    }

    public String addHero(String name, String characterClass, int level, int maxHp, int armorClass,
                          int str, int dex, int con, int intel, int wis, int cha) {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя изменять состав отряда во время активного боя.");
        }
        PlayerCharacter hero = new PlayerCharacter(
                str, dex, con, intel, wis, cha, name, level, maxHp, characterClass, armorClass);
        assignDefaultHeroAbilities(hero);
        party.addCharacter(hero);
        return "В отряд \"" + party.getName() + "\" добавлен: " + hero.describe();
    }

    public String removeHero(String name) {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя удалять персонажей из отряда во время активного боя.");
        }
        if (!party.removeCharacterByName(name)) {
            throw new GameRuleException("Персонаж \"" + name + "\" не найден в отряде.");
        }
        return "Персонаж \"" + name + "\" удален из отряда.";
    }

    public String reviveHero(String name, int hp) {
        if (tracker.isActive()) {
            throw new GameRuleException("Воскрешение через команду доступно вне боя (в бою используйте исцеление).");
        }
        if (!party.reviveMember(name, hp)) {
            throw new GameRuleException("Персонаж \"" + name + "\" не найден в отряде.");
        }
        return "Персонаж \"" + name + "\" воскрешен (" + hp + " HP).";
    }

    public String reviveAll(int hp) {
        if (tracker.isActive()) {
            throw new GameRuleException("Массовое воскрешение доступно вне боя.");
        }
        if (party.isEmpty()) {
            throw new GameRuleException("Отряд пуст.");
        }
        party.reviveAll(hp);
        return "Все павшие персонажи отряда \"" + party.getName() + "\" воскрешены (" + hp + " HP).";
    }

    public String getPartySummary() {
        return party.formatParty();
    }

    public String getBestiarySummary() {
        return bestiary.formatCatalog();
    }

    public String generateEncounter(CombatDifficulty difficulty) {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя генерировать новое столкновение во время активного боя.");
        }

        preparedEnemies = encounterGenerator.generateEncounter(party, bestiary, difficulty);
        double winChance = encounterGenerator.simulateCombat(party, preparedEnemies);

        StringBuilder sb = new StringBuilder();
        sb.append("Подобрана группа противников (сложность: ")
                .append(difficulty.getDisplayName()).append("):\n");
        for (int i = 0; i < preparedEnemies.size(); i++) {
            sb.append("  ").append(i + 1).append(". ").append(preparedEnemies.get(i).describe()).append("\n");
        }
        sb.append("Расчетный шанс победы отряда (")
                .append(encounterGenerator.getSimulations()).append(" симуляций): ")
                .append(String.format(Locale.US, "%.1f", winChance)).append("%");
        return sb.toString();
    }

    public String simulateEncounter() {
        if (party.isEmpty()) {
            throw new GameRuleException("Отряд персонажей пуст.");
        }
        if (preparedEnemies.isEmpty()) {
            throw new GameRuleException("Группа противников еще не подобрана.");
        }

        double winChance = encounterGenerator.simulateCombat(party, preparedEnemies);
        return "Результат симуляции (" + encounterGenerator.getSimulations()
                + " боев): шанс победы отряда \"" + party.getName() + "\" составляет "
                + String.format(Locale.US, "%.1f", winChance) + "%.";
    }

    private boolean isEnemyNameTaken(String name) {
        String targetLower = name.toLowerCase(Locale.ROOT);
        if (tracker.isActive()) {
            return findCombatant(name) != null;
        }
        return preparedEnemies.stream()
                .anyMatch(enemy -> enemy != null && enemy.getName().toLowerCase(Locale.ROOT).equals(targetLower));
    }

    private String makeUniqueEnemyName(String baseName) {
        if (!isEnemyNameTaken(baseName)) {
            return baseName;
        }
        int counter = 2;
        while (true) {
            String candidate = baseName + " #" + counter;
            if (!isEnemyNameTaken(candidate)) {
                return candidate;
            }
            counter++;
        }
    }

    public String addEnemyFromBestiary(String key, String customName, int customInitiative) {
        BaseCreature spawned = (customName == null || customName.isEmpty())
                ? bestiary.spawn(key)
                : bestiary.spawn(key, customName);
        if (!(spawned instanceof EnemyCreature enemy)) {
            throw new GameRuleException("Шаблон \"" + key + "\" не является вражеским существом.");
        }

        if (customName == null || customName.isEmpty()) {
            enemy.setName(makeUniqueEnemyName(enemy.getName()));
        } else if (isEnemyNameTaken(customName)) {
            throw new GameRuleException(
                    "Участник с именем \"" + customName + "\" уже присутствует в текущем столкновении.");
        }

        if (tracker.isActive()) {
            int init = (customInitiative >= 0) ? customInitiative : enemy.rollInitiative();
            tracker.add(enemy, init);
            return "Подкрепление вступило в бой: " + enemy.describe() + " [Инициатива " + init + "]";
        }

        preparedEnemies.add(enemy);
        return "В список противников добавлен: " + enemy.describe();
    }

    public String addCustomEnemy(String name, int maxHp, int armorClass, double cr, int xpReward,
                                 String type, String attackDice, DamageType damageType, int customInitiative) {
        if (name == null || name.isEmpty()) {
            throw new InvalidStatException("Имя противника не может быть пустым.");
        }

        String finalName = makeUniqueEnemyName(name);
        EnemyCreature enemy = new EnemyCreature(
                12, 12, 12, 10, 10, 10, finalName, maxHp, cr, xpReward, type, armorClass);
        enemy.addAbility(new AttackAbility("Атака", attackDice, damageType, "str", true));

        if (tracker.isActive()) {
            int init = (customInitiative >= 0) ? customInitiative : enemy.rollInitiative();
            tracker.add(enemy, init);
            return "Пользовательское подкрепление вступило в бой: " + enemy.describe()
                    + " [Инициатива " + init + "]";
        }

        preparedEnemies.add(enemy);
        return "В список противников добавлен пользовательский враг: " + enemy.describe();
    }

    public String removePreparedEnemy(String name) {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя удалять врагов из списка подготовки во время активного боя.");
        }

        String targetLower = name.toLowerCase(Locale.ROOT);
        for (int i = 0; i < preparedEnemies.size(); i++) {
            EnemyCreature enemy = preparedEnemies.get(i);
            if (enemy != null && enemy.getName().toLowerCase(Locale.ROOT).equals(targetLower)) {
                preparedEnemies.remove(i);
                return "Противник \"" + enemy.getName() + "\" удалён из списка подготовки.";
            }
        }
        throw new GameRuleException("Противник \"" + name + "\" не найден в списке подготовки.");
    }

    public String clearPreparedEnemies() {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя очищать список подготовки во время активного боя.");
        }
        if (preparedEnemies.isEmpty()) {
            return "Список подготовленных противников и так пуст.";
        }
        int count = preparedEnemies.size();
        preparedEnemies.clear();
        return "Список подготовленных противников очищен (удалено: " + count + ").";
    }

    public String getPreparedEnemiesSummary() {
        if (preparedEnemies.isEmpty()) {
            return "Группа противников не сформирована.";
        }
        StringBuilder sb = new StringBuilder();
        sb.append("Подготовленные противники (").append(preparedEnemies.size()).append("):\n");
        for (int i = 0; i < preparedEnemies.size(); i++) {
            sb.append("  ").append(i + 1).append(". ").append(preparedEnemies.get(i).describe()).append("\n");
        }
        return sb.toString();
    }

    public String startBattle(String encounterName) {
        if (tracker.isActive()) {
            throw new GameRuleException("Бой уже запущен.");
        }
        if (party.isEmpty()) {
            throw new GameRuleException("Невозможно начать бой: в отряде нет персонажей.");
        }
        if (party.isDefeated()) {
            throw new GameRuleException(
                    "Невозможно начать бой: все персонажи отряда мертвы. Сначала выполните команду revive.");
        }
        if (preparedEnemies.isEmpty()) {
            throw new GameRuleException(
                    "Невозможно начать бой: противники не подобраны. Используйте generateEncounter или addEnemy.");
        }

        tracker.clear();
        tracker.setName(encounterName);
        pendingRewards.clear();

        for (PlayerCharacter hero : party.getMembers()) {
            if (!hero.isDefeated()) {
                tracker.add(hero, hero.rollInitiative());
            }
        }
        for (EnemyCreature enemy : preparedEnemies) {
            if (!enemy.isDefeated()) {
                tracker.add(enemy, enemy.rollInitiative());
            }
        }

        tracker.startCombat();

        StringBuilder sb = new StringBuilder();
        sb.append(ConsoleUI.CLEAR_SCREEN).append(tracker.formatQueue());
        BaseCreature actor = tracker.getCurrentActor();
        if (actor != null) {
            sb.append("\n")
                    .append(ConsoleUI.YELLOW).append("Текущий ход: ").append(actor.getName())
                    .append(" [Инициатива ").append(tracker.getCurrentInitiative()).append("]")
                    .append(ConsoleUI.RESET).append("\n");
            if (actor.canAct()) {
                sb.append(getCurrentActorAbilities());
            }
        }
        return sb.toString();
    }

    private BaseCreature findCombatant(String name) {
        BaseCreature exact = tracker.findByName(name);
        if (exact != null) {
            return exact;
        }
        String targetLower = name.toLowerCase(Locale.ROOT);
        for (TurnTracker.Entry<BaseCreature> entry : tracker.getEntries()) {
            if (entry.creature() != null
                    && entry.creature().getName().toLowerCase(Locale.ROOT).equals(targetLower)) {
                return entry.creature();
            }
        }
        return null;
    }

    private BaseCreature resolveTarget(String target) {
        boolean isNumber = !target.isEmpty() && target.chars().allMatch(ch -> ch >= '0' && ch <= '9');

        if (isNumber) {
            List<TurnTracker.Entry<BaseCreature>> entries = tracker.getEntries();
            if (entries.isEmpty()) {
                throw new GameRuleException("В трекере ходов нет участников.");
            }
            int idx;
            try {
                idx = Integer.parseInt(target);
            } catch (NumberFormatException ex) {
                throw new InvalidStatException(
                        "Некорректный номер цели (доступно от 1 до " + entries.size() + ").");
            }
            if (idx <= 0 || idx > entries.size()) {
                throw new InvalidStatException(
                        "Некорректный номер цели (доступно от 1 до " + entries.size() + ").");
            }
            return entries.get(idx - 1).creature();
        }

        BaseCreature found = findCombatant(target);
        if (found == null) {
            throw new GameRuleException("Цель \"" + target + "\" не найдена среди участников боя.");
        }
        return found;
    }

    private String evaluateBattleOutcome() {
        if (!tracker.isActive()) {
            return "";
        }

        boolean anyEnemyAlive = tracker.getEntries().stream()
                .anyMatch(e -> e.creature() instanceof EnemyCreature enemy && !enemy.isDefeated());

        if (!anyEnemyAlive) {
            tracker.endCombat();
            preparedEnemies.clear();

            StringBuilder sb = new StringBuilder();
            sb.append(ConsoleUI.CLEAR_SCREEN).append(ConsoleUI.BOLD).append(ConsoleUI.GREEN)
                    .append("=== ПОБЕДА ОТРЯДА \"").append(party.getName()).append("\" ===")
                    .append(ConsoleUI.RESET).append("\n\n");

            Coins totalCoins = Coins.ZERO;
            int totalXp = 0;
            List<Reward> items = new ArrayList<>();

            for (Reward r : pendingRewards) {
                totalCoins = totalCoins.plus(r.getCoins());
                totalXp += r.getXp();
                if (r.hasItem()) {
                    items.add(new Reward(r.getItemName(), r.getItemRarity()));
                }
            }

            if (totalCoins.compareTo(Coins.ZERO) > 0 || totalXp > 0) {
                sb.append(party.distributeReward(new Reward(totalCoins, totalXp)));
            }
            for (Reward itemReward : items) {
                sb.append(party.distributeReward(itemReward));
            }

            pendingRewards.clear();
            tracker.logEvent("Победа отряда. Награды распределены.");
            return sb.toString();
        }

        if (party.isDefeated()) {
            party.markAllDefeated();
            tracker.endCombat();
            preparedEnemies.clear();
            pendingRewards.clear();
            tracker.logEvent("Поражение отряда. Все персонажи погибли.");

            return ConsoleUI.CLEAR_SCREEN + ConsoleUI.BOLD + ConsoleUI.RED
                    + "=== ПОРАЖЕНИЕ ОТРЯДА \"" + party.getName() + "\" ===" + ConsoleUI.RESET + "\n\n"
                    + ConsoleUI.YELLOW + "Все персонажи получили статус \"Мертв\"." + ConsoleUI.RESET
                    + " Для продолжения воскресите героев командой " + ConsoleUI.CYAN + "revive" + ConsoleUI.RESET + ".";
        }

        return "";
    }

    public String getBattleStatus() {
        if (!tracker.isActive()) {
            return "Активного боя сейчас нет.\n" + party.formatParty() + "\n" + getPreparedEnemiesSummary();
        }
        return tracker.formatQueue();
    }

    public String getCurrentActorAbilities() {
        if (!tracker.isActive()) {
            throw new GameRuleException("Бой не активен.");
        }
        BaseCreature actor = tracker.getCurrentActor();
        if (actor == null) {
            throw new GameRuleException("Не удалось определить активного участника.");
        }

        List<Ability> abilities = actor.getAbilities();
        StringBuilder sb = new StringBuilder();
        sb.append("Способности персонажа ").append(actor.getName()).append(":\n");
        if (abilities.isEmpty()) {
            sb.append("  (нет доступных способностей)\n");
            return sb.toString();
        }
        for (int i = 0; i < abilities.size(); i++) {
            sb.append("  ").append(i + 1).append(". ").append(abilities.get(i).describe()).append("\n");
        }
        return sb.toString();
    }

    public String useCurrentActorAbility(int oneBasedIndex, String targetName) {
        if (!tracker.isActive()) {
            throw new GameRuleException("Нельзя применить способность: бой не запущен.");
        }
        if (oneBasedIndex <= 0) {
            throw new InvalidStatException("Номер способности должен начинаться с 1.");
        }

        BaseCreature actor = tracker.getCurrentActor();
        if (actor == null) {
            throw new GameRuleException("Нет активного существа.");
        }

        BaseCreature target = resolveTarget(targetName);
        ActionResult result = actor.useAbility(oneBasedIndex - 1, target);
        tracker.logEvent(result.description());

        StringBuilder sb = new StringBuilder(result.description());

        if (target instanceof EnemyCreature enemyTarget && enemyTarget.isDefeated()) {
            Reward loot = lootGenerator.generateLoot(enemyTarget);
            pendingRewards.add(loot);
            tracker.removeDefeated();
            sb.append("\n").append(enemyTarget.getName())
                    .append(" повержен и удален из трекера ходов!\n")
                    .append(loot.describe());
        }

        String outcome = evaluateBattleOutcome();
        if (!outcome.isEmpty()) {
            sb.append(outcome);
        }
        return sb.toString();
    }

    public String rollCurrentActorDeathSave() {
        if (!tracker.isActive()) {
            throw new GameRuleException("Бой не активен.");
        }
        BaseCreature actor = tracker.getCurrentActor();
        if (!(actor instanceof PlayerCharacter hero)) {
            throw new GameRuleException("Спасброски от смерти совершают только персонажи игроков.");
        }

        String msg = hero.rollDeathSavingThrow();
        tracker.logEvent(msg);

        String outcome = evaluateBattleOutcome();
        return outcome.isEmpty() ? msg : msg + outcome;
    }

    public String applyCondition(String targetName, String conditionName, int durationRounds, boolean blocksActions) {
        if (!tracker.isActive()) {
            throw new GameRuleException("Наложение временных состояний доступно во время боя.");
        }
        BaseCreature target = resolveTarget(targetName);
        Condition cond = new Condition(conditionName, durationRounds, blocksActions);
        if (!target.applyCondition(cond)) {
            throw new DeadCreatureException(target.getName());
        }
        String msg = "На " + target.getName() + " наложено состояние: " + cond.describe();
        tracker.logEvent(msg);
        return msg;
    }

    public String nextTurn() {
        if (!tracker.isActive()) {
            throw new GameRuleException("Бой не активен.");
        }

        String turnInfo = tracker.nextTurn();
        String outcome = evaluateBattleOutcome();
        if (!outcome.isEmpty()) {
            return turnInfo + outcome;
        }
        if (!tracker.isActive()) {
            return turnInfo;
        }

        StringBuilder sb = new StringBuilder();
        sb.append(ConsoleUI.CLEAR_SCREEN).append(tracker.formatQueue())
                .append("\n").append(ConsoleUI.YELLOW).append(turnInfo).append(ConsoleUI.RESET);

        BaseCreature current = tracker.getCurrentActor();
        if (current != null) {
            if (current instanceof PlayerCharacter hero && hero.isUnconscious()) {
                sb.append("\n").append(ConsoleUI.YELLOW)
                        .append("Внимание: ").append(hero.getName())
                        .append(" без сознания (0 HP). Выполните команду deathSave.")
                        .append(ConsoleUI.RESET);
            } else if (current.canAct()) {
                sb.append("\n").append(getCurrentActorAbilities());
            }
        }

        return sb.toString();
    }

    public String endBattle() {
        if (!tracker.isActive()) {
            throw new GameRuleException("Активного боя нет.");
        }
        tracker.endCombat();
        pendingRewards.clear();
        return "Бой завершен вручную ведущим игры.";
    }

    public String getCombatLog() {
        return tracker.formatCombatLog();
    }

    public String getBattleExtremes() {
        BaseCreature lowest = tracker.findLowestHp();
        BaseCreature highest = tracker.findHighestHp();
        if (lowest == null || highest == null) {
            return "В трекере ходов нет участников.";
        }
        return "Минимальное здоровье: " + lowest.describe() + "\n"
                + "Максимальное здоровье: " + highest.describe();
    }

    private BaseCreature resolveAnyTarget(String target) {
        if (tracker.isActive()) {
            return resolveTarget(target);
        }

        boolean isNumber = !target.isEmpty() && target.chars().allMatch(ch -> ch >= '0' && ch <= '9');
        if (isNumber) {
            throw new GameRuleException(
                    "Вне боя указывайте имя цели (номера участников доступны во время боя из команды status).");
        }

        String targetLower = target.toLowerCase(Locale.ROOT);
        for (PlayerCharacter hero : party.getMembers()) {
            if (hero != null && hero.getName().toLowerCase(Locale.ROOT).equals(targetLower)) {
                return hero;
            }
        }
        for (EnemyCreature enemy : preparedEnemies) {
            if (enemy != null && enemy.getName().toLowerCase(Locale.ROOT).equals(targetLower)) {
                return enemy;
            }
        }

        throw new GameRuleException(
                "Цель \"" + target + "\" не найдена в отряде или среди подготовленных противников.");
    }

    public String applyDirectDamage(String targetName, int amount, DamageType damageType) {
        DamageType effectiveType = (damageType != null) ? damageType : DamageType.BLUDGEONING;
        BaseCreature target = resolveAnyTarget(targetName);
        boolean wasAtZero = (amount > 0 && target instanceof PlayerCharacter hero && hero.getCurrentHp() == 0);

        int actualDamage = target.takeDamage(amount, effectiveType);

        StringBuilder sb = new StringBuilder();
        if (wasAtZero && target instanceof PlayerCharacter hero) {
            sb.append("Ведущий наносит урон по персонажу без сознания ")
                    .append(hero.getName())
                    .append(" (провалов спасбросков от смерти: ")
                    .append(hero.getFailedSavingThrows()).append("/3")
                    .append(hero.isDefeated() ? ", персонаж погиб" : "")
                    .append(").");
        } else {
            sb.append("Ведущий наносит ").append(actualDamage).append(" ед. урона (")
                    .append(effectiveType.getDisplayName()).append(", базовый: ").append(amount)
                    .append(") цели ").append(target.getName())
                    .append(" (HP: ").append(target.getCurrentHp()).append("/").append(target.getMaxHp()).append(").");
        }

        if (tracker.isActive()) {
            tracker.logEvent(sb.toString());

            if (target instanceof EnemyCreature enemyTarget && enemyTarget.isDefeated()) {
                Reward loot = lootGenerator.generateLoot(enemyTarget);
                pendingRewards.add(loot);
                tracker.removeDefeated();
                sb.append("\n").append(enemyTarget.getName())
                        .append(" повержен и удален из трекера ходов!\n")
                        .append(loot.describe());
            }

            String outcome = evaluateBattleOutcome();
            if (!outcome.isEmpty()) {
                sb.append(outcome);
            }
        } else if (target instanceof EnemyCreature enemyTarget && enemyTarget.isDefeated()) {
            preparedEnemies.remove(enemyTarget);
            sb.append("\n").append(enemyTarget.getName()).append(" погиб и удален из списка подготовки.");
        }

        return sb.toString();
    }

    public String applyDirectHeal(String targetName, int amount) {
        BaseCreature target = resolveAnyTarget(targetName);
        int restored = target.heal(amount);

        String msg = "Ведущий исцеляет " + target.getName() + " на " + restored
                + " HP (текущее здоровье: " + target.getCurrentHp() + "/" + target.getMaxHp() + ").";
        if (tracker.isActive()) {
            tracker.logEvent(msg);
        }
        return msg;
    }

    public boolean isBattleActive() {
        return tracker.isActive();
    }

    public boolean hasBestiaryKey(String key) {
        return key != null && bestiary.contains(key.toLowerCase(Locale.ROOT));
    }

    public String clearParty() {
        if (tracker.isActive()) {
            throw new GameRuleException("Нельзя очищать отряд во время активного боя.");
        }
        if (party.isEmpty()) {
            return "Отряд \"" + party.getName() + "\" и так пуст.";
        }
        int count = party.size();
        party.clear();
        return "Отряд \"" + party.getName() + "\" очищен (удалено персонажей: " + count + ").";
    }

    public String registerBestiaryEnemy(String key, String name, String type, int maxHp, int armorClass,
                                        double cr, int xpReward, String attackName, String attackDice,
                                        DamageType damageType, String attackStat,
                                        int str, int dex, int con, int intel, int wis, int cha) {
        String normalizedKey = (key != null) ? key.toLowerCase(Locale.ROOT) : "";
        if (normalizedKey.isEmpty()) {
            throw new InvalidStatException("Ключ шаблона не может быть пустым.");
        }
        if (bestiary.contains(normalizedKey)) {
            throw new GameRuleException("Шаблон с ключом \"" + normalizedKey + "\" уже есть в бестиарии.");
        }
        if (name == null || name.isEmpty()) {
            throw new InvalidStatException("Имя существа не может быть пустым.");
        }

        // Проверка корректности формулы костей до сохранения
        DiceUtils.rollDiceFormula(attackDice);

        EnemyCreature enemy = new EnemyCreature(
                str, dex, con, intel, wis, cha, name, maxHp, cr, xpReward, type, armorClass);
        enemy.addAbility(new AttackAbility(attackName, attackDice, damageType, attackStat, true));

        String desc = enemy.describe();
        bestiary.register(normalizedKey, enemy);

        return "В бестиарий добавлен новый шаблон [" + normalizedKey + "]: " + desc;
    }

    public String getPrompt() {
        if (!tracker.isActive()) {
            return ConsoleUI.DIM + "[Подготовка] " + ConsoleUI.RESET + "> ";
        }
        BaseCreature actor = tracker.getCurrentActor();
        String name = (actor != null) ? actor.getName() : "?";
        return ConsoleUI.CYAN + "[Р" + tracker.getRound() + " | " + name + "] " + ConsoleUI.RESET + "> ";
    }
}