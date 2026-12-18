package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

public class AttackAbility extends Ability {
    private final String damageDice;
    private final DamageType damageType;
    private final String attackStat;
    private final boolean addStatToDamage;
    private final boolean isSavingThrow;
    private final String saveStat;
    private final boolean halfDamageOnSave;
    private final Condition onHitCondition;

    public AttackAbility(String name, String damageDice, DamageType damageType, String attackStat,
                         boolean addStatToDamage) {
        this(name, damageDice, damageType, attackStat, addStatToDamage, null, false);
    }

    public AttackAbility(String name, String damageDice, DamageType damageType, String attackStat,
                         boolean addStatToDamage, Condition onHitCondition) {
        this(name, damageDice, damageType, attackStat, addStatToDamage, onHitCondition, false);
    }

    public AttackAbility(String name, String damageDice, DamageType damageType, String attackStat,
                         boolean addStatToDamage, Condition onHitCondition, boolean requiresSlot) {
        super(name, requiresSlot);
        if (damageDice == null || damageDice.isEmpty()) {
            throw new InvalidStatException("Формула урона способности не может быть пустой.");
        }
        this.damageDice = damageDice;
        this.damageType = damageType;
        this.attackStat = attackStat;
        this.addStatToDamage = addStatToDamage;
        this.isSavingThrow = false;
        this.saveStat = "";
        this.halfDamageOnSave = false;
        this.onHitCondition = (onHitCondition != null) ? new Condition(onHitCondition) : null;
    }

    public AttackAbility(String name, String damageDice, DamageType damageType, String casterStat,
                         String targetSaveStat, boolean halfDamageOnSave, Condition onHitCondition,
                         boolean requiresSlot) {
        super(name, requiresSlot);
        if (damageDice == null || damageDice.isEmpty()) {
            throw new InvalidStatException("Формула урона способности не может быть пустой.");
        }
        this.damageDice = damageDice;
        this.damageType = damageType;
        this.attackStat = casterStat;
        this.addStatToDamage = false;
        this.isSavingThrow = true;
        this.saveStat = targetSaveStat;
        this.halfDamageOnSave = halfDamageOnSave;
        this.onHitCondition = (onHitCondition != null) ? new Condition(onHitCondition) : null;
    }

    public int calculateSaveDC(BaseCreature actor) {
        return 8 + actor.calculateModifier(attackStat) + actor.getProficiencyBonus();
    }

    @Override
    public ActionResult apply(BaseCreature actor, BaseCreature target) {
        if (target.isDefeated()) {
            throw new DeadCreatureException(target.getName());
        }

        StringBuilder sb = new StringBuilder();

        if (!isSavingThrow) {
            int d20 = DiceUtils.rollD20();
            int attackBonus = actor.calculateModifier(attackStat) + actor.getProficiencyBonus();
            int totalAttack = d20 + attackBonus;
            boolean isCrit = (d20 == 20);
            boolean isHit = (d20 != 1) && (isCrit || totalAttack >= target.getArmorClass());

            sb.append(actor.getName()).append(" использует \"").append(name)
                    .append("\" против ").append(target.getName())
                    .append(" (бросок атаки: ").append(d20).append("+").append(attackBonus)
                    .append("=").append(totalAttack).append(" против КЗ ").append(target.getArmorClass())
                    .append("): ");

            if (!isHit) {
                sb.append("промах.");
                return new ActionResult(false, sb.toString());
            }

            int rawDamage = DiceUtils.rollDiceFormula(damageDice);
            if (isCrit) {
                rawDamage += DiceUtils.rollDiceFormula(damageDice);
            }
            if (addStatToDamage) {
                rawDamage += actor.calculateModifier(attackStat);
            }
            rawDamage = Math.max(0, rawDamage);

            int actualDamage = target.takeDamage(rawDamage, damageType);
            sb.append(isCrit ? "критический удар! " : "попадание! ")
                    .append("Нанесено ").append(actualDamage).append(" ед. урона (")
                    .append(damageType.getDisplayName()).append(", базовый: ").append(rawDamage).append(").");

            if (onHitCondition != null && !target.isDefeated()) {
                target.applyCondition(onHitCondition);
                sb.append(" Накладывается состояние: ").append(onHitCondition.describe()).append(".");
            }

            return new ActionResult(true, sb.toString());
        }

        int dc = calculateSaveDC(actor);
        int saveRoll = DiceUtils.rollD20() + target.calculateModifier(saveStat);
        boolean saved = (saveRoll >= dc);

        sb.append(actor.getName()).append(" применяет \"").append(name)
                .append("\" на ").append(target.getName())
                .append(" (спасбросок ").append(saveStat)
                .append(": ").append(saveRoll).append(" vs СЛ ").append(dc).append("): ");

        int rawDamage = Math.max(0, DiceUtils.rollDiceFormula(damageDice));
        if (saved) {
            if (!halfDamageOnSave) {
                sb.append("успех, эффект полностью избегнут.");
                return new ActionResult(false, sb.toString());
            }
            rawDamage /= 2;
            int actualDamage = target.takeDamage(rawDamage, damageType);
            sb.append("успех (половина урона), нанесено ").append(actualDamage)
                    .append(" ед. урона (").append(damageType.getDisplayName()).append(").");
            return new ActionResult(true, sb.toString());
        }

        int actualDamage = target.takeDamage(rawDamage, damageType);
        sb.append("провал! Нанесено ").append(actualDamage)
                .append(" ед. урона (").append(damageType.getDisplayName()).append(").");

        if (onHitCondition != null && !target.isDefeated()) {
            target.applyCondition(onHitCondition);
            sb.append(" Накладывается состояние: ").append(onHitCondition.describe()).append(".");
        }

        return new ActionResult(true, sb.toString());
    }

    @Override
    public String describe() {
        StringBuilder sb = new StringBuilder();
        sb.append(name).append(" [")
                .append(isSavingThrow ? ("Спасбросок " + saveStat) : ("Атака (" + attackStat + ")"))
                .append(", урон: ").append(damageDice)
                .append(" (").append(damageType.getDisplayName()).append(")");
        if (onHitCondition != null) {
            sb.append(", эффект: ").append(onHitCondition.getName());
        }
        sb.append("]");
        return sb.toString();
    }
}