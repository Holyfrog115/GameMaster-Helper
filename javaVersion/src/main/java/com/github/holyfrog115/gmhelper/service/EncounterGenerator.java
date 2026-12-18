package com.github.holyfrog115.gmhelper.service;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.Ability;
import com.github.holyfrog115.gmhelper.model.AttackAbility;
import com.github.holyfrog115.gmhelper.model.BaseCreature;
import com.github.holyfrog115.gmhelper.model.EnemyCreature;
import com.github.holyfrog115.gmhelper.model.HealAbility;
import com.github.holyfrog115.gmhelper.model.Party;
import com.github.holyfrog115.gmhelper.model.PlayerCharacter;
import com.github.holyfrog115.gmhelper.model.TurnTracker;
import com.github.holyfrog115.gmhelper.repository.Bestiary;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.IdentityHashMap;
import java.util.List;
import java.util.Map;

public class EncounterGenerator {
    private record Candidate(String key, EnemyCreature proto, double power) {
    }

    private int simulations = 1000;

    public EncounterGenerator() {
        this(1000);
    }

    public EncounterGenerator(int simulations) {
        setSimulations(simulations);
    }

    public int getSimulations() {
        return simulations;
    }

    public void setSimulations(int simulations) {
        if (simulations < 1) {
            throw new InvalidStatException("Количество симуляций должно быть >= 1.");
        }
        this.simulations = simulations;
    }

    private static double getDifficultyMultiplier(CombatDifficulty difficulty) {
        return switch (difficulty) {
            case EASY -> 0.7;
            case MEDIUM -> 1.10;
            case HARD -> 1.20;
            case DEADLY -> 1.50;
        };
    }

    private static double evaluateEnemyPower(EnemyCreature enemy) {
        double crPart = (enemy.getChallengeRating() > 0.0) ? (enemy.getChallengeRating() * 24.0) : 6.0;
        double hpPart = enemy.getMaxHp() * 0.45;
        double acPart = (enemy.getArmorClass() - 10) * 2.0;
        return Math.max(4.0, crPart + hpPart + acPart);
    }

    private static double getTargetWinChance(CombatDifficulty difficulty) {
        return switch (difficulty) {
            case EASY -> 85.0;
            case MEDIUM -> 60.0;
            case HARD -> 42.0;
            case DEADLY -> 20.0;
        };
    }

    public List<EnemyCreature> generateEncounter(Party party, Bestiary bestiary, CombatDifficulty difficulty) {
        if (party.isEmpty()) {
            throw new GameRuleException("Невозможно подобрать противников: отряд персонажей пуст.");
        }
        if (party.isDefeated()) {
            throw new GameRuleException(
                    "Невозможно подобрать противников: все персонажи в отряде мертвы или без сознания.");
        }

        List<Candidate> allEnemies = new ArrayList<>();
        for (String key : bestiary.getKeys()) {
            BaseCreature tmpl = bestiary.findTemplate(key);
            if (tmpl instanceof EnemyCreature enemy) {
                allEnemies.add(new Candidate(key, enemy, evaluateEnemyPower(enemy)));
            }
        }

        if (allEnemies.isEmpty()) {
            throw new GameRuleException("В бестиарии нет шаблонов противников для подбора.");
        }

        double partyCount = party.getAliveMembers().size();
        double totalBudget = party.calculateAveragePower() * partyCount * getDifficultyMultiplier(difficulty);
        double minUnitCost = totalBudget * 0.12;

        List<Candidate> suitable = new ArrayList<>();
        for (Candidate cand : allEnemies) {
            if (cand.power() <= totalBudget * 1.15 && cand.power() >= minUnitCost * 0.5) {
                suitable.add(cand);
            }
        }

        if (suitable.isEmpty()) {
            throw new GameRuleException("Не удалось подобрать подходящих противников для сложности \""
                    + difficulty.getDisplayName() + "\". Попробуйте изменить сложность.");
        }

        double targetWin = getTargetWinChance(difficulty);
        List<EnemyCreature> bestGroup = new ArrayList<>();
        double bestDistance = Double.MAX_VALUE;

        final int maxAttempts = 12;
        final int maxEnemies = 5;
        int probeRuns = Math.min(simulations, 80);

        for (int attempt = 0; attempt < maxAttempts; attempt++) {
            List<String> chosenKeys = new ArrayList<>();
            double remainingBudget = totalBudget;

            while (chosenKeys.size() < maxEnemies) {
                List<Candidate> affordable = new ArrayList<>();
                for (Candidate cand : suitable) {
                    if (cand.power() <= remainingBudget * 1.05) {
                        affordable.add(cand);
                    }
                }

                if (affordable.isEmpty()) {
                    break;
                }

                int idx = DiceUtils.rollDice(1, affordable.size()) - 1;
                Candidate pick = affordable.get(idx);
                chosenKeys.add(pick.key());
                remainingBudget -= pick.power();

                if (remainingBudget < totalBudget * 0.2) {
                    break;
                }
            }

            if (chosenKeys.isEmpty()) {
                Candidate cheapest = Collections.min(suitable, Comparator.comparingDouble(Candidate::power));
                chosenKeys.add(cheapest.key());
            }

            Map<String, Integer> totalPerKey = new HashMap<>();
            for (String key : chosenKeys) {
                totalPerKey.merge(key, 1, Integer::sum);
            }

            Map<String, Integer> currentIndexPerKey = new HashMap<>();
            List<EnemyCreature> candidateGroup = new ArrayList<>(chosenKeys.size());

            for (String key : chosenKeys) {
                BaseCreature spawned = bestiary.spawn(key);
                if (!(spawned instanceof EnemyCreature enemy)) {
                    continue;
                }

                if (totalPerKey.get(key) > 1) {
                    int num = currentIndexPerKey.merge(key, 1, Integer::sum);
                    enemy.setName(enemy.getName() + " #" + num);
                }

                candidateGroup.add(enemy);
            }

            double winChance = simulateCombatRuns(party, candidateGroup, probeRuns);
            double distance = Math.abs(winChance - targetWin);

            if (distance < bestDistance) {
                bestDistance = distance;
                bestGroup = candidateGroup;
            }

            if (distance <= 7.0) {
                break;
            }
        }

        return bestGroup;
    }

    public double simulateCombat(Party party, List<EnemyCreature> enemies) {
        return simulateCombatRuns(party, enemies, simulations);
    }

    private double simulateCombatRuns(Party party, List<EnemyCreature> enemies, int runs) {
        if (runs < 1 || party.isEmpty() || party.isDefeated()) {
            return 0.0;
        }
        if (enemies.isEmpty()) {
            return 100.0;
        }

        int partyWins = 0;

        for (int sim = 0; sim < runs; sim++) {
            Party simParty = party.cloneParty();
            List<EnemyCreature> simEnemies = new ArrayList<>(enemies.size());
            for (EnemyCreature enemy : enemies) {
                if (enemy != null) {
                    simEnemies.add(enemy.clone());
                }
            }

            TurnTracker<BaseCreature> tracker = new TurnTracker<>("Симуляция", 1);
            for (PlayerCharacter hero : simParty.getMembers()) {
                if (!hero.isDefeated()) {
                    tracker.add(hero, hero.rollInitiative());
                }
            }
            for (EnemyCreature enemy : simEnemies) {
                if (!enemy.isDefeated()) {
                    tracker.add(enemy, enemy.rollInitiative());
                }
            }

            if (tracker.isEmpty()) {
                continue;
            }

            tracker.startCombat();
            Map<BaseCreature, Integer> healsUsed = new IdentityHashMap<>();

            final int maxSimulationRounds = 50;
            while (tracker.isActive() && tracker.getRound() <= maxSimulationRounds) {
                boolean allEnemiesDead = simEnemies.stream().allMatch(BaseCreature::isDefeated);
                if (allEnemiesDead) {
                    partyWins++;
                    break;
                }
                if (simParty.isDefeated()) {
                    break;
                }

                BaseCreature actor = tracker.getCurrentActor();
                if (actor == null) {
                    break;
                }

                PlayerCharacter heroActor = (actor instanceof PlayerCharacter pc) ? pc : null;
                if (heroActor != null && heroActor.getCurrentHp() == 0 && !heroActor.isDefeated()) {
                    heroActor.takeTurn();
                } else if (actor.canAct()) {
                    List<Ability> abilities = actor.getAbilities();

                    int healIdx = -1;
                    int attackIdx = -1;
                    for (int i = 0; i < abilities.size(); i++) {
                        if (healIdx < 0 && abilities.get(i) instanceof HealAbility) {
                            healIdx = i;
                        }
                        if (attackIdx < 0 && abilities.get(i) instanceof AttackAbility) {
                            attackIdx = i;
                        }
                    }

                    boolean acted = false;

                    if (healIdx >= 0) {
                        boolean requiresSlot = abilities.get(healIdx).requiresSlot();
                        int healLimit = requiresSlot ? 2 : 1;

                        if (healsUsed.getOrDefault(actor, 0) < healLimit) {
                            BaseCreature woundedAlly = null;
                            if (!requiresSlot) {
                                if (actor.getCurrentHp() < actor.getMaxHp() / 2) {
                                    woundedAlly = actor;
                                }
                            } else if (heroActor != null) {
                                for (PlayerCharacter ally : simParty.getMembers()) {
                                    if (!ally.isDefeated() && ally.getCurrentHp() < ally.getMaxHp() / 2) {
                                        if (woundedAlly == null
                                                || ally.getCurrentHp() < woundedAlly.getCurrentHp()) {
                                            woundedAlly = ally;
                                        }
                                    }
                                }
                            } else {
                                for (EnemyCreature ally : simEnemies) {
                                    if (!ally.isDefeated() && ally.getCurrentHp() < ally.getMaxHp() / 2) {
                                        if (woundedAlly == null
                                                || ally.getCurrentHp() < woundedAlly.getCurrentHp()) {
                                            woundedAlly = ally;
                                        }
                                    }
                                }
                            }

                            if (woundedAlly != null) {
                                try {
                                    actor.useAbility(healIdx, woundedAlly);
                                    healsUsed.merge(actor, 1, Integer::sum);
                                    acted = true;
                                } catch (GameRuleException ignored) {
                                }
                            }
                        }
                    }

                    if (!acted) {
                        BaseCreature target = null;
                        if (heroActor != null) {
                            List<EnemyCreature> aliveEnemies = new ArrayList<>();
                            for (EnemyCreature e : simEnemies) {
                                if (!e.isDefeated()) {
                                    aliveEnemies.add(e);
                                }
                            }
                            if (!aliveEnemies.isEmpty()) {
                                target = Collections.min(
                                        aliveEnemies, Comparator.comparingInt(BaseCreature::getCurrentHp));
                            }
                        } else {
                            List<PlayerCharacter> consciousHeroes = simParty.getAliveMembers();
                            if (!consciousHeroes.isEmpty()) {
                                int idx = DiceUtils.rollDice(1, consciousHeroes.size()) - 1;
                                target = consciousHeroes.get(idx);
                            } else {
                                for (PlayerCharacter h : simParty.getMembers()) {
                                    if (!h.isDefeated()) {
                                        target = h;
                                        break;
                                    }
                                }
                            }
                        }

                        if (target != null) {
                            if (attackIdx >= 0) {
                                try {
                                    actor.useAbility(attackIdx, target);
                                } catch (GameRuleException ignored) {
                                }
                            } else {
                                int attackRoll = DiceUtils.rollD20()
                                        + actor.calculateModifier("str")
                                        + actor.getProficiencyBonus();
                                if (attackRoll >= target.getArmorClass()) {
                                    int dmg = Math.max(1, DiceUtils.rollDice(1, 6) + actor.calculateModifier("str"));
                                    target.takeDamage(dmg);
                                }
                            }
                        }
                    }
                }

                allEnemiesDead = simEnemies.stream().allMatch(BaseCreature::isDefeated);
                if (allEnemiesDead) {
                    partyWins++;
                    break;
                }
                if (simParty.isDefeated()) {
                    break;
                }

                tracker.nextTurn();
            }
        }

        return 100.0 * partyWins / runs;
    }
}