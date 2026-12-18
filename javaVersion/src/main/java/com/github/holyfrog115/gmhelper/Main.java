package com.github.holyfrog115.gmhelper;

import com.github.holyfrog115.gmhelper.service.GameSession;

import java.io.PrintStream;
import java.nio.charset.StandardCharsets;

public class Main {
    public static void main(String[] args) {
        System.setOut(new PrintStream(System.out, true, StandardCharsets.UTF_8));

        GameSession session = new GameSession();
        CLI cli = new CLI(session);
        cli.run();
    }
}