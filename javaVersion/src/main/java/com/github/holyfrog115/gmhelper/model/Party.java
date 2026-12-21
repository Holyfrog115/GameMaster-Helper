package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public class Party {
    private String name;
    private final List<PlayerCharacter> members = new ArrayList<>();
    public static final int MAX_MEMBERS = 10;

    public Party() {
        this("Отряд искателей приключений");
    }

    public Party(String name) {
        this.name = name;
    }

    public Party(PlayerCharacter character) {
        this();
        addCharacter(character);
    }

    public Party(List<PlayerCharacter> characters) {
        this();
        addCharacter(characters);
    }

    public String getName() {
        return name;
    }

    public void setName(String name) {
        this.name = name;
    }

    public List<PlayerCharacter> getMembers() {
        return Collections.unmodifiableList(members);
    }

    public boolean isEmpty() {
        return members.isEmpty();
    }

    public boolean isFull() {
        return members.size() >= MAX_MEMBERS;
    }

    public int size() {
        return members.size();
    }

    public void clear() {
        members.clear();
    }

    public Party cloneParty() {
        Party copy = new Party(name);
        for (PlayerCharacter member : members) {
            if (member != null) {
                copy.addCharacter(member.clone());
            }
        }
        return copy;
    }

    public void addCharacter(PlayerCharacter character) {
        if (character == null || members.contains(character)) {
            return;
        }
        if (members.size() >= MAX_MEMBERS) {
            throw new GameRuleException(
                    "Невозможно добавить персонажа: в отряде не может быть больше " + MAX_MEMBERS + " участников."
            );
        }
        members.add(character);
    }

    public void addCharacter(List<PlayerCharacter> characters) {
        if (characters == null) {
            return;
        }
        for (PlayerCharacter character : characters) {
            addCharacter(character);
        }
    }

    public void removeCharacter(int oneBasedIndex) {
        if (oneBasedIndex <= 0 || (oneBasedIndex - 1) >= members.size()) {
            throw new IndexOutOfBoundsException("Некорректный номер участника группы.");
        }
        members.remove(oneBasedIndex - 1);
    }

    public void removeCharacter(PlayerCharacter character) {
        members.removeIf(member -> member == character);
    }

    public boolean removeCharacterByName(String targetName) {
        return members.removeIf(member -> member.getName().equals(targetName));
    }

    public PlayerCharacter findMember(String targetName) {
        return members.stream()
                .filter(member -> member.getName().equals(targetName))
                .findFirst()
                .orElse(null);
    }

    public int calcAvgLevel() {
        if (members.isEmpty()) {
            return 0;
        }
        int totalLevel = 0;
        for (PlayerCharacter character : members) {
            totalLevel += character.getLevel();
        }
        return totalLevel / members.size();
    }

    public double calculateAveragePower() {
        if (members.isEmpty()) {
            return 0.0;
        }
        double totalPower = 0.0;
        for (PlayerCharacter member : members) {
            double memberPower = member.getLevel() * 12.0
                    + member.getMaxHp() * 0.5
                    + (member.getArmorClass() - 10) * 2.0;
            totalPower += Math.max(1.0, memberPower);
        }
        return totalPower / members.size();
    }

    public boolean isDefeated() {
        if (members.isEmpty()) {
            return true;
        }
        return members.stream().allMatch(m -> m.isDefeated() || m.getCurrentHp() <= 0);
    }

    public void markAllDefeated() {
        for (PlayerCharacter member : members) {
            member.forceDefeat();
        }
    }

    public void reviveAll(int hp) {
        for (PlayerCharacter member : members) {
            if (member.isDefeated() || member.getCurrentHp() == 0) {
                member.revive(hp);
            }
        }
    }

    public boolean reviveMember(String targetName, int hp) {
        PlayerCharacter member = findMember(targetName);
        if (member == null) {
            return false;
        }
        member.revive(hp);
        return true;
    }

    public List<PlayerCharacter> getAliveMembers() {
        return members.stream()
                .filter(member -> !member.isDefeated() && member.getCurrentHp() > 0)
                .toList();
    }

    public boolean searchCharacter(String targetName) {
        if (targetName == null) {
            return false;
        }
        return members.stream().anyMatch(member -> member.getName().contains(targetName));
    }

    public boolean searchCharacterByFullName(String targetName) {
        if (targetName == null) {
            return false;
        }
        return members.stream().anyMatch(member -> member.getName().equals(targetName));
    }

    public String distributeReward(Reward reward) {
        if (members.isEmpty()) {
            throw new GameRuleException("Невозможно распределить награду: в группе нет участников.");
        }

        StringBuilder sb = new StringBuilder();
        sb.append(reward.describe()).append("\n");

        int count = members.size();
        if (reward.getXp() > 0) {
            int xpPerMember = reward.getXp() / count;
            for (PlayerCharacter member : members) {
                member.addXp(xpPerMember);
            }
            sb.append("Каждому участнику начислено: +").append(xpPerMember).append(" XP\n");
        }

        if (reward.getCoins().compareTo(Coins.ZERO) > 0) {
            Coins coinsPerMember = reward.getCoins().dividedBy(count);
            for (PlayerCharacter member : members) {
                member.addCoins(coinsPerMember);
            }
            sb.append("Каждому участнику выдано: ").append(coinsPerMember).append("\n");
        }

        if (reward.hasItem()) {
            List<PlayerCharacter> alive = getAliveMembers();
            PlayerCharacter recipient = alive.isEmpty() ? members.get(0) : alive.get(0);
            sb.append("Предмет \"").append(reward.getItemName())
                    .append("\" получает ").append(recipient.getName()).append("\n");
        }

        return sb.toString();
    }

    public void sortByLevel() {
        members.sort((a, b) -> Integer.compare(b.getLevel(), a.getLevel()));
    }

    public String formatParty() {
        StringBuilder sb = new StringBuilder("Отряд \"").append(name).append("\"");
        if (members.isEmpty()) {
            sb.append(" пуст.");
            return sb.toString();
        }
        sb.append(" (ср. уровень: ").append(calcAvgLevel())
                .append(", ср. сила: ").append((int) calculateAveragePower())
                .append("):\n");
        for (int i = 0; i < members.size(); i++) {
            sb.append("  ").append(i + 1).append(". ").append(members.get(i).describe()).append("\n");
        }
        return sb.toString();
    }

    @Override
    public String toString() {
        return formatParty();
    }
}