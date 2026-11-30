import javax.swing.*;
import javax.swing.border.EmptyBorder;
import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.util.ArrayList;
import java.util.List;

/**
 * Java Swing graphical frontend for the C++ Treasure Hunt engine.
 * Communicates with the compiled C++ binary (treasure_hunt --protocol) over stdin/stdout.
 */
public class TreasureHuntGUI extends JFrame {

    private static class GameState {
        String status = "PLAYING";
        String difficulty = "Medium";
        int rows = 11;
        int cols = 13;
        int hp = 3, maxHp = 3;
        int stamina = 65, maxStamina = 65;
        int score = 0;
        int moves = 0;
        int treasuresCollected = 0, totalTreasures = 4;
        int relics = 0;
        int radarPings = 3;
        boolean exitOpen = false;
        String proximity = "COLD";
        String event = "Welcome to Treasure Hunt!";
        List<String> grid = new ArrayList<>();
    }

    private Process engineProcess;
    private BufferedWriter engineIn;
    private BufferedReader engineOut;
    private GameState state = new GameState();

    private final BoardPanel boardPanel = new BoardPanel();
    private final JLabel hpLabel = new JLabel();
    private final JLabel staminaLabel = new JLabel();
    private final JLabel scoreLabel = new JLabel();
    private final JLabel treasureLabel = new JLabel();
    private final JLabel radarLabel = new JLabel();
    private final JLabel proximityLabel = new JLabel();
    private final JTextArea logArea = new JTextArea(8, 24);
    private final JComboBox<String> difficultyBox = new JComboBox<>(new String[]{"Easy", "Medium", "Hard"});

    public TreasureHuntGUI() {
        super("Treasure Hunt — C++ Engine & Java Swing Graphics");
        setDefaultCloseOperation(JFrame.DISPOSE_ON_CLOSE);
        setMinimumSize(new Dimension(920, 640));
        getContentPane().setBackground(new Color(20, 24, 33));
        setLayout(new BorderLayout(10, 10));

        if (!startEngine()) {
            JOptionPane.showMessageDialog(
                this,
                "Could not find or start the C++ engine executable (treasure_hunt.exe / treasure_hunt).\n\n"
                    + "Please compile the C++ code first using build.bat or CMake,\n"
                    + "then run: java -cp out TreasureHuntGUI",
                "C++ Engine Not Found",
                JOptionPane.ERROR_MESSAGE
            );
            System.exit(1);
        }

        buildUI();
        setupKeyBindings();
        readNextState();
        refreshUI();

        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                stopEngine();
            }
        });

        pack();
        setLocationRelativeTo(null);
    }

    private boolean startEngine() {
        String[] candidates = {
            "treasure_hunt.exe",
            "./treasure_hunt",
            "build/treasure_hunt.exe",
            "build/treasure_hunt",
            "../treasure_hunt.exe",
            "../treasure_hunt"
        };

        File exeFile = null;
        for (String path : candidates) {
            File f = new File(path);
            if (f.exists() && f.isFile()) {
                exeFile = f;
                break;
            }
        }
        if (exeFile == null) {
            return false;
        }

        try {
            ProcessBuilder pb = new ProcessBuilder(exeFile.getAbsolutePath(), "--protocol");
            pb.redirectErrorStream(true);
            engineProcess = pb.start();
            engineIn = new BufferedWriter(new OutputStreamWriter(engineProcess.getOutputStream()));
            engineOut = new BufferedReader(new InputStreamReader(engineProcess.getInputStream()));
            return true;
        } catch (IOException ex) {
            return false;
        }
    }

    private void stopEngine() {
        try {
            if (engineIn != null) {
                engineIn.write("QUIT\n");
                engineIn.flush();
            }
        } catch (IOException ignored) {
        }
        if (engineProcess != null && engineProcess.isAlive()) {
            engineProcess.destroy();
        }
    }

    private void sendCommand(String cmd) {
        if (engineIn == null) return;
        try {
            engineIn.write(cmd + "\n");
            engineIn.flush();
            readNextState();
            refreshUI();
        } catch (IOException ex) {
            logArea.append("Engine communication error: " + ex.getMessage() + "\n");
        }
    }

    private void readNextState() {
        try {
            String line;
            GameState next = new GameState();
            boolean inState = false;
            boolean inGrid = false;

            while ((line = engineOut.readLine()) != null) {
                if (line.equals("BEGIN_STATE")) {
                    inState = true;
                    continue;
                }
                if (!inState) continue;
                if (line.equals("END_STATE")) {
                    break;
                }
                if (line.equals("GRID_START")) {
                    inGrid = true;
                    continue;
                }
                if (line.equals("GRID_END")) {
                    inGrid = false;
                    continue;
                }
                if (inGrid) {
                    next.grid.add(line);
                    continue;
                }

                int sp = line.indexOf(' ');
                String key = sp > 0 ? line.substring(0, sp) : line;
                String val = sp > 0 ? line.substring(sp + 1) : "";
                switch (key) {
                    case "STATUS": next.status = val; break;
                    case "DIFFICULTY": next.difficulty = val; break;
                    case "SIZE": {
                        String[] p = val.split(" ");
                        next.rows = Integer.parseInt(p[0]);
                        next.cols = Integer.parseInt(p[1]);
                        break;
                    }
                    case "HP": {
                        String[] p = val.split(" ");
                        next.hp = Integer.parseInt(p[0]);
                        next.maxHp = Integer.parseInt(p[1]);
                        break;
                    }
                    case "STAMINA": {
                        String[] p = val.split(" ");
                        next.stamina = Integer.parseInt(p[0]);
                        next.maxStamina = Integer.parseInt(p[1]);
                        break;
                    }
                    case "SCORE": next.score = Integer.parseInt(val); break;
                    case "MOVES": next.moves = Integer.parseInt(val); break;
                    case "TREASURES": {
                        String[] p = val.split(" ");
                        next.treasuresCollected = Integer.parseInt(p[0]);
                        next.totalTreasures = Integer.parseInt(p[1]);
                        break;
                    }
                    case "RELICS": next.relics = Integer.parseInt(val); break;
                    case "RADAR": next.radarPings = Integer.parseInt(val); break;
                    case "EXIT_OPEN": next.exitOpen = val.equals("1"); break;
                    case "PROXIMITY": next.proximity = val; break;
                    case "EVENT": next.event = val; break;
                    default: break;
                }
            }
            this.state = next;
        } catch (IOException ex) {
            logArea.append("Failed to read state from engine.\n");
        }
    }

    private void buildUI() {
        JPanel topHud = new JPanel(new GridLayout(1, 6, 8, 8));
        topHud.setBackground(new Color(28, 34, 47));
        topHud.setBorder(new EmptyBorder(10, 14, 10, 14));

        styleStatLabel(hpLabel, new Color(255, 107, 107));
        styleStatLabel(staminaLabel, new Color(105, 219, 124));
        styleStatLabel(scoreLabel, new Color(255, 212, 59));
        styleStatLabel(treasureLabel, new Color(252, 196, 25));
        styleStatLabel(radarLabel, new Color(102, 217, 232));
        styleStatLabel(proximityLabel, new Color(255, 169, 77));

        topHud.add(hpLabel);
        topHud.add(staminaLabel);
        topHud.add(treasureLabel);
        topHud.add(scoreLabel);
        topHud.add(radarLabel);
        topHud.add(proximityLabel);
        add(topHud, BorderLayout.NORTH);

        boardPanel.setBorder(new EmptyBorder(10, 14, 10, 6));
        add(boardPanel, BorderLayout.CENTER);

        JPanel sidePanel = new JPanel();
        sidePanel.setLayout(new BoxLayout(sidePanel, BoxLayout.Y_AXIS));
        sidePanel.setBackground(new Color(28, 34, 47));
        sidePanel.setBorder(new EmptyBorder(12, 12, 12, 12));
        sidePanel.setPreferredSize(new Dimension(280, 560));

        JLabel title = new JLabel("EXPEDITION CONTROLS");
        title.setForeground(new Color(255, 212, 59));
        title.setFont(new Font("SansSerif", Font.BOLD, 14));
        title.setAlignmentX(Component.LEFT_ALIGNMENT);
        sidePanel.add(title);
        sidePanel.add(Box.createVerticalStrut(10));

        JPanel diffPanel = new JPanel(new FlowLayout(FlowLayout.LEFT, 6, 0));
        diffPanel.setOpaque(false);
        diffPanel.setAlignmentX(Component.LEFT_ALIGNMENT);
        difficultyBox.setSelectedItem("Medium");
        JButton newGameBtn = createStyledButton("New Game", new Color(59, 130, 246));
        newGameBtn.addActionListener(e -> {
            String diff = ((String) difficultyBox.getSelectedItem()).toUpperCase();
            logArea.setText("");
            sendCommand("NEW " + diff);
        });
        diffPanel.add(difficultyBox);
        diffPanel.add(newGameBtn);
        sidePanel.add(diffPanel);
        sidePanel.add(Box.createVerticalStrut(14));

        JPanel dpad = new JPanel(new GridLayout(3, 3, 6, 6));
        dpad.setOpaque(false);
        dpad.setMaximumSize(new Dimension(250, 120));
        dpad.setAlignmentX(Component.LEFT_ALIGNMENT);

        JButton upBtn = createStyledButton("W / Up", new Color(55, 65, 81));
        JButton leftBtn = createStyledButton("A / Left", new Color(55, 65, 81));
        JButton pingBtn = createStyledButton("Ping (R)", new Color(14, 116, 144));
        JButton rightBtn = createStyledButton("D / Right", new Color(55, 65, 81));
        JButton downBtn = createStyledButton("S / Down", new Color(55, 65, 81));

        upBtn.addActionListener(e -> sendCommand("MOVE W"));
        downBtn.addActionListener(e -> sendCommand("MOVE S"));
        leftBtn.addActionListener(e -> sendCommand("MOVE A"));
        rightBtn.addActionListener(e -> sendCommand("MOVE D"));
        pingBtn.addActionListener(e -> sendCommand("PING"));

        dpad.add(new JLabel());
        dpad.add(upBtn);
        dpad.add(new JLabel());
        dpad.add(leftBtn);
        dpad.add(pingBtn);
        dpad.add(rightBtn);
        dpad.add(new JLabel());
        dpad.add(downBtn);
        dpad.add(new JLabel());
        sidePanel.add(dpad);
        sidePanel.add(Box.createVerticalStrut(14));

        JLabel logTitle = new JLabel("ADVENTURE LOG");
        logTitle.setForeground(new Color(148, 163, 184));
        logTitle.setFont(new Font("SansSerif", Font.BOLD, 12));
        logTitle.setAlignmentX(Component.LEFT_ALIGNMENT);
        sidePanel.add(logTitle);
        sidePanel.add(Box.createVerticalStrut(4));

        logArea.setEditable(false);
        logArea.setLineWrap(true);
        logArea.setWrapStyleWord(true);
        logArea.setBackground(new Color(15, 23, 42));
        logArea.setForeground(new Color(226, 232, 240));
        logArea.setFont(new Font("Monospaced", Font.PLAIN, 12));
        JScrollPane scroll = new JScrollPane(logArea);
        scroll.setAlignmentX(Component.LEFT_ALIGNMENT);
        sidePanel.add(scroll);
        sidePanel.add(Box.createVerticalStrut(10));

        JTextArea legend = new JTextArea(
            "Keys: WASD / Arrows to Move, R to Radar Ping\n"
            + "Legend:\n"
            + "  Blue Circle  = Explorer (@)\n"
            + "  Gold Chest   = Treasure ($)\n"
            + "  Purple Gem   = Ancient Relic (*)\n"
            + "  Red Spikes   = Spike Trap (^)\n"
            + "  Crimson Orb  = Guardian (G)\n"
            + "  Green Cross  = Healing Potion (+)\n"
            + "  Cyan Wave    = Sonar Battery (?)\n"
            + "  Archway      = Exit Portal (E/O)"
        );
        legend.setEditable(false);
        legend.setOpaque(false);
        legend.setForeground(new Color(180, 190, 210));
        legend.setFont(new Font("SansSerif", Font.PLAIN, 11));
        legend.setAlignmentX(Component.LEFT_ALIGNMENT);
        sidePanel.add(legend);

        add(sidePanel, BorderLayout.EAST);
    }

    private void styleStatLabel(JLabel lbl, Color fg) {
        lbl.setForeground(fg);
        lbl.setFont(new Font("SansSerif", Font.BOLD, 13));
        lbl.setHorizontalAlignment(SwingConstants.CENTER);
        lbl.setOpaque(true);
        lbl.setBackground(new Color(17, 24, 39));
        lbl.setBorder(BorderFactory.createCompoundBorder(
            BorderFactory.createLineBorder(new Color(55, 65, 81)),
            new EmptyBorder(6, 8, 6, 8)
        ));
    }

    private JButton createStyledButton(String text, Color bg) {
        JButton btn = new JButton(text);
        btn.setBackground(bg);
        btn.setForeground(Color.WHITE);
        btn.setFocusPainted(false);
        btn.setFont(new Font("SansSerif", Font.BOLD, 12));
        return btn;
    }

    private void setupKeyBindings() {
        JRootPane root = getRootPane();
        InputMap im = root.getInputMap(JComponent.WHEN_IN_FOCUSED_WINDOW);
        ActionMap am = root.getActionMap();

        bindKey(im, am, KeyEvent.VK_W, "up", () -> sendCommand("MOVE W"));
        bindKey(im, am, KeyEvent.VK_UP, "up", () -> sendCommand("MOVE W"));
        bindKey(im, am, KeyEvent.VK_S, "down", () -> sendCommand("MOVE S"));
        bindKey(im, am, KeyEvent.VK_DOWN, "down", () -> sendCommand("MOVE S"));
        bindKey(im, am, KeyEvent.VK_A, "left", () -> sendCommand("MOVE A"));
        bindKey(im, am, KeyEvent.VK_LEFT, "left", () -> sendCommand("MOVE A"));
        bindKey(im, am, KeyEvent.VK_D, "right", () -> sendCommand("MOVE D"));
        bindKey(im, am, KeyEvent.VK_RIGHT, "right", () -> sendCommand("MOVE D"));
        bindKey(im, am, KeyEvent.VK_R, "ping", () -> sendCommand("PING"));
    }

    private void bindKey(InputMap im, ActionMap am, int keyCode, String actionKey, Runnable fn) {
        im.put(KeyStroke.getKeyStroke(keyCode, 0), actionKey);
        am.put(actionKey, new AbstractAction() {
            @Override
            public void actionPerformed(ActionEvent e) {
                fn.run();
            }
        });
    }

    private void refreshUI() {
        hpLabel.setText("HP: " + state.hp + " / " + state.maxHp);
        staminaLabel.setText("Stamina: " + state.stamina + " / " + state.maxStamina);
        treasureLabel.setText("Treasures: " + state.treasuresCollected + " / " + state.totalTreasures);
        scoreLabel.setText("Score: " + state.score);
        radarLabel.setText("Radar: " + state.radarPings);
        proximityLabel.setText("Signal: " + state.proximity);

        if (state.proximity.contains("HOT")) {
            proximityLabel.setForeground(new Color(255, 87, 87));
        } else if (state.proximity.equals("WARM")) {
            proximityLabel.setForeground(new Color(255, 193, 7));
        } else if (state.proximity.equals("EXIT OPEN")) {
            proximityLabel.setForeground(new Color(81, 207, 102));
        } else {
            proximityLabel.setForeground(new Color(116, 192, 252));
        }

        if (state.event != null && !state.event.isEmpty()) {
            logArea.append("> " + state.event + "\n");
            logArea.setCaretPosition(logArea.getDocument().getLength());
        }

        boardPanel.repaint();

        if (state.status.equals("WON")) {
            JOptionPane.showMessageDialog(this,
                "VICTORY!\n\n" + state.event,
                "Expedition Complete", JOptionPane.INFORMATION_MESSAGE);
        } else if (state.status.equals("LOST")) {
            JOptionPane.showMessageDialog(this,
                "GAME OVER\n\n" + state.event,
                "Expedition Failed", JOptionPane.WARNING_MESSAGE);
        }
    }

    private class BoardPanel extends JPanel {
        BoardPanel() {
            setBackground(new Color(20, 24, 33));
            addMouseListener(new MouseAdapter() {
                @Override
                public void mouseClicked(MouseEvent e) {
                    handleBoardClick(e.getX(), e.getY());
                }
            });
        }

        private void handleBoardClick(int mx, int my) {
            if (state.grid.isEmpty()) return;
            int rows = state.rows;
            int cols = state.cols;
            int pad = 12;
            int cellSize = Math.min((getWidth() - 2 * pad) / cols, (getHeight() - 2 * pad) / rows);
            if (cellSize <= 0) return;

            int ox = (getWidth() - cellSize * cols) / 2;
            int oy = (getHeight() - cellSize * rows) / 2;
            int clickedCol = (mx - ox) / cellSize;
            int clickedRow = (my - oy) / cellSize;

            int pr = -1, pc = -1;
            for (int r = 0; r < rows && r < state.grid.size(); r++) {
                int idx = state.grid.get(r).indexOf('@');
                if (idx >= 0) {
                    pr = r;
                    pc = idx;
                    break;
                }
            }
            if (pr < 0) return;

            int dr = clickedRow - pr;
            int dc = clickedCol - pc;
            if (Math.abs(dr) + Math.abs(dc) == 1) {
                if (dr == -1) sendCommand("MOVE W");
                else if (dr == 1) sendCommand("MOVE S");
                else if (dc == -1) sendCommand("MOVE A");
                else if (dc == 1) sendCommand("MOVE D");
            }
        }

        @Override
        protected void paintComponent(Graphics g) {
            super.paintComponent(g);
            if (state.grid.isEmpty()) return;

            Graphics2D g2 = (Graphics2D) g.create();
            g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);

            int rows = state.rows;
            int cols = state.cols;
            int pad = 12;
            int cell = Math.min((getWidth() - 2 * pad) / cols, (getHeight() - 2 * pad) / rows);
            int ox = (getWidth() - cell * cols) / 2;
            int oy = (getHeight() - cell * rows) / 2;

            for (int r = 0; r < rows && r < state.grid.size(); r++) {
                String rowStr = state.grid.get(r);
                for (int c = 0; c < cols && c < rowStr.length(); c++) {
                    char ch = rowStr.charAt(c);
                    int x = ox + c * cell;
                    int y = oy + r * cell;
                    drawTile(g2, ch, x, y, cell);
                }
            }
            g2.dispose();
        }

        private void drawTile(Graphics2D g2, char ch, int x, int y, int s) {
            if (ch == '~') {
                g2.setColor(new Color(15, 19, 28));
                g2.fillRect(x, y, s, s);
                g2.setColor(new Color(28, 35, 50));
                g2.drawRect(x, y, s, s);
                g2.fillOval(x + s / 2 - 2, y + s / 2 - 2, 4, 4);
                return;
            }

            // Base explored floor
            g2.setColor(new Color(40, 48, 66));
            g2.fillRect(x, y, s, s);
            g2.setColor(new Color(55, 65, 85));
            g2.drawRect(x, y, s, s);

            int m = Math.max(4, s / 6);
            switch (ch) {
                case '#':
                    g2.setColor(new Color(88, 96, 114));
                    g2.fillRoundRect(x + 2, y + 2, s - 4, s - 4, 6, 6);
                    g2.setColor(new Color(120, 130, 150));
                    g2.drawLine(x + 4, y + s / 2, x + s - 5, y + s / 2);
                    break;
                case '$':
                    g2.setColor(new Color(250, 204, 21));
                    g2.fillRoundRect(x + m, y + m + 2, s - 2 * m, s - 2 * m - 2, 6, 6);
                    g2.setColor(new Color(161, 98, 7));
                    g2.fillRect(x + m, y + s / 2 - 2, s - 2 * m, 4);
                    break;
                case '*':
                    g2.setColor(new Color(192, 132, 252));
                    int[] px = {x + s / 2, x + s - m, x + s / 2, x + m};
                    int[] py = {y + m, y + s / 2, y + s - m, y + s / 2};
                    g2.fillPolygon(px, py, 4);
                    break;
                case '^':
                    g2.setColor(new Color(239, 68, 68));
                    int[] sx = {x + m, x + s / 2, x + s - m};
                    int[] sy = {y + s - m, y + m, y + s - m};
                    g2.fillPolygon(sx, sy, 3);
                    break;
                case '+':
                    g2.setColor(new Color(34, 197, 94));
                    g2.fillRoundRect(x + s / 2 - s / 8, y + m, s / 4, s - 2 * m, 4, 4);
                    g2.fillRoundRect(x + m, y + s / 2 - s / 8, s - 2 * m, s / 4, 4, 4);
                    break;
                case '?':
                    g2.setColor(new Color(34, 211, 238));
                    g2.drawOval(x + m, y + m, s - 2 * m, s - 2 * m);
                    g2.fillOval(x + s / 2 - 4, y + s / 2 - 4, 8, 8);
                    break;
                case 'E':
                case 'O':
                    g2.setColor(ch == 'O' ? new Color(16, 185, 129) : new Color(217, 119, 6));
                    g2.fillRoundRect(x + m, y + m, s - 2 * m, s - 2 * m, 10, 10);
                    g2.setColor(Color.WHITE);
                    g2.drawString(String.valueOf(ch), x + s / 2 - 4, y + s / 2 + 5);
                    break;
                case 'G':
                    g2.setColor(new Color(220, 38, 38));
                    g2.fillOval(x + m, y + m, s - 2 * m, s - 2 * m);
                    g2.setColor(Color.YELLOW);
                    g2.fillOval(x + s / 3, y + s / 3, 4, 4);
                    g2.fillOval(x + 2 * s / 3 - 4, y + s / 3, 4, 4);
                    break;
                case '@':
                    g2.setColor(new Color(56, 189, 248));
                    g2.fillOval(x + m - 1, y + m - 1, s - 2 * m + 2, s - 2 * m + 2);
                    g2.setColor(Color.WHITE);
                    g2.drawOval(x + m - 1, y + m - 1, s - 2 * m + 2, s - 2 * m + 2);
                    break;
                default:
                    break;
            }
        }
    }

    public static void main(String[] args) {
        SwingUtilities.invokeLater(() -> {
            TreasureHuntGUI gui = new TreasureHuntGUI();
            gui.setVisible(true);
        });
    }
}
