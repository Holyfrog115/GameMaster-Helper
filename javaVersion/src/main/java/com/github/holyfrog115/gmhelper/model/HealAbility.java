package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

public class HealAbility extends Ability {
    private final String healDice;
    private final String casterStat;

    public HealAbility(String name, String healDice, String casterStat, boolean requiresSlot) {
        super(name, requiresSlot);
        if (healDice == null || healDice.isEmpty()) {
            throw new InvalidStatException("Формула лечения не может быть пустой.");
        }
        this.healDice = healDice;
        this.casterStat = (casterStat != null) ? casterStat : "";
    }

    @Override
    public ActionResult apply(BaseCreature actor, BaseCreature target) {
        if (target.isDefeated()) {
            throw new DeadCreatureException(target.getName());
        }

        int bonus = casterStat.isEmpty() ? 0 : actor.calculateModifier(casterStat);
        int healAmount = Math.max(1, DiceUtils.rollDiceFormula(healDice) + bonus);
        int restored = target.heal(healAmount);

        String desc = actor.getName() + " использует \"" + name + "\" на " + target.getName()
                + " и восстанавливает " + restored + " HP (текущее здоровье: "
                + target.getCurrentHp() + "/" + target.getMaxHp() + ").";
        return new ActionResult(true, desc);
    }

    @Override
    public String describe() {
        return name + " [Лечение: " + healDice + (casterStat.isEmpty() ? "" : (" + " + casterStat)) + "]";
    }
}