package com.github.holyfrog115.gmhelper.exception;

public class DeadCreatureException extends GameRuleException {
    public DeadCreatureException(String creatureName) {
        super("Невозможно применить действие: существо \"" + creatureName + "\" погибло.");
    }
}
