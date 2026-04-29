import java.awt.*;
import java.awt.event.*;
import javax.swing.*;

/**
 * Versão Java do Motor do Jogo Luta de Campeões
 * Demonstra como o mesmo jogo poderia ser implementado em Java
 * 
 * @author Desenvolvedor
 * @version 1.0
 */

public class FightingGame extends JPanel implements KeyListener, Runnable {
    
    private Thread gameThread;
    private boolean isRunning = false;
    private boolean[] keys = new boolean[256];
    
    private Fighter player;
    private Fighter enemy;
    private GameState gameState;
    
    private int width = 800;
    private int height = 500;
    private int fps = 60;
    
    public FightingGame() {
        setPreferredSize(new Dimension(width, height));
        setBackground(new Color(135, 206, 235)); // Céu
        addKeyListener(this);
        setFocusable(true);
        
        // Inicializar personagens
        player = new Fighter(100, height - 80, true);
        enemy = new Fighter(width - 150, height - 80, false);
        gameState = new GameState(player, enemy);
        
        // Iniciar thread de jogo
        gameThread = new Thread(this);
        gameThread.start();
    }
    
    @Override
    public void run() {
        isRunning = true;
        long lastTime = System.nanoTime();
        double amountToDraw = 0;
        double ns = 1000000000.0 / fps;
        
        while (isRunning) {
            long now = System.nanoTime();
            amountToDraw += (now - lastTime) / ns;
            lastTime = now;
            
            if (amountToDraw >= 1) {
                update();
                repaint();
                amountToDraw--;
            }
        }
    }
    
    private void update() {
        if (gameState.isGameRunning()) {
            // Input do jogador
            handlePlayerInput();
            
            // IA do inimigo
            updateEnemyAI();
            
            // Atualizar personagens
            player.update(width, height);
            enemy.update(width, height);
            
            // Verificar colisões
            checkCollisions();
            
            // Checar condições de vitória
            checkGameStatus();
        }
    }
    
    private void handlePlayerInput() {
        final int SPEED = 5;
        
        if (keys['a']) {
            player.setVelocityX(-SPEED);
            player.setDirection(-1);
        } else if (keys['d']) {
            player.setVelocityX(SPEED);
            player.setDirection(1);
        }
        
        if (keys['w'] && !player.isJumping()) {
            player.jump();
        }
        
        player.setBlocking(keys[' ']);
        
        if (keys['k']) {
            player.punch(enemy);
            keys['k'] = false;
        }
        
        if (keys['l']) {
            player.kick(enemy);
            keys['l'] = false;
        }
    }
    
    private void updateEnemyAI() {
        double distance = Math.abs(enemy.getX() - player.getX());
        double aggressiveness = 0.3 + (gameState.getEnemyLevel() * 0.1);
        
        if (distance > 150) {
            // Mover-se em direção ao jogador
            if (player.getX() > enemy.getX()) {
                enemy.setVelocityX(3);
                enemy.setDirection(1);
            } else {
                enemy.setVelocityX(-3);
                enemy.setDirection(-1);
            }
        }
        
        // Ações de combate
        double random = Math.random();
        if (random < aggressiveness * 0.4) {
            enemy.punch(player);
        } else if (random < aggressiveness * 0.7) {
            enemy.kick(player);
        } else {
            enemy.setBlocking(true);
        }
    }
    
    private void checkCollisions() {
        // Implementar detecção de colisão entre ataques e personagens
    }
    
    private void checkGameStatus() {
        if (!player.isAlive()) {
            gameState.endGame(false);
        } else if (!enemy.isAlive()) {
            gameState.nextRound();
            // Reinicializar personagens para novo round
            player.setHealth(100);
            enemy.setHealth(100 * (1 + gameState.getEnemyLevel() * 0.2));
        }
    }
    
    @Override
    public void paintComponent(Graphics g) {
        super.paintComponent(g);
        Graphics2D g2d = (Graphics2D) g;
        g2d.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        
        // Desenhar cenário
        g2d.setColor(Color.GREEN);
        g2d.fillRect(0, height - 30, width, 30);
        
        // Desenhar personagens
        player.draw(g2d);
        enemy.draw(g2d);
        
        // Desenhar UI
        drawUI(g2d);
    }
    
    private void drawUI(Graphics2D g) {
        g.setColor(Color.WHITE);
        g.setFont(new Font("Arial", Font.BOLD, 16));
        g.drawString("HP: " + (int) player.getHealth(), 20, 30);
        g.drawString("Inimigo HP: " + (int) enemy.getHealth(), width - 200, 30);
        g.drawString("Round: " + gameState.getRound(), width / 2 - 50, 30);
    }
    
    @Override
    public void keyPressed(KeyEvent e) {
        if (e.getKeyCode() < 256) {
            keys[e.getKeyCode()] = true;
        }
    }
    
    @Override
    public void keyReleased(KeyEvent e) {
        if (e.getKeyCode() < 256) {
            keys[e.getKeyCode()] = false;
        }
    }
    
    @Override
    public void keyTyped(KeyEvent e) {
    }
    
    public static void main(String[] args) {
        JFrame frame = new JFrame("Luta de Campeões - Versão Java");
        FightingGame game = new FightingGame();
        
        frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        frame.add(game);
        frame.pack();
        frame.setLocationRelativeTo(null);
        frame.setVisible(true);
    }
}

/**
 * Classe Fighter representa um personagem no jogo
 */
class Fighter {
    private double x, y;
    private double velocityX = 0;
    private double velocityY = 0;
    private int width = 50;
    private int height = 80;
    
    private double health;
    private double maxHealth = 100;
    private double stamina = 100;
    private boolean isJumping = false;
    private boolean isBlocking = false;
    private int direction = 1; // 1 = direita, -1 = esquerda
    
    private boolean isPlayer;
    
    public Fighter(double x, double y, boolean isPlayer) {
        this.x = x;
        this.y = y;
        this.health = maxHealth;
        this.isPlayer = isPlayer;
    }
    
    public void update(int screenWidth, int screenHeight) {
        // Aplicar gravidade
        velocityY += 0.5;
        if (velocityY > 10) velocityY = 10;
        
        // Atualizar posição
        x += velocityX;
        y += velocityY;
        
        // Colisão com chão
        if (y + height >= screenHeight) {
            y = screenHeight - height;
            velocityY = 0;
            isJumping = false;
        }
        
        // Limites horizontais
        if (x < 0) x = 0;
        if (x + width > screenWidth) x = screenWidth - width;
        
        // Fricção
        velocityX *= 0.9;
        
        // Regeneração de stamina
        if (stamina < 100) {
            stamina += 0.3;
        }
    }
    
    public void draw(Graphics2D g) {
        // Desenhar corpo
        Color color = isPlayer ? Color.GREEN : Color.RED;
        g.setColor(color);
        g.fillRect((int) x, (int) y, width, height);
        
        // Desenhar cabeça
        g.fillRect((int) x + 10, (int) y - 15, 30, 25);
        
        // Desenhar bloqueio
        if (isBlocking) {
            g.setColor(Color.YELLOW);
            g.setStroke(new BasicStroke(3));
            g.drawRect((int) x - 10, (int) y - 5, width + 20, height + 10);
        }
    }
    
    public void takeDamage(double amount) {
        if (isBlocking) {
            amount *= 0.3;
        }
        health -= amount;
        if (health < 0) health = 0;
    }
    
    public void punch(Fighter target) {
        double distance = Math.abs(x - target.x);
        if (distance < 70) {
            target.takeDamage(10);
            stamina -= 10;
        }
    }
    
    public void kick(Fighter target) {
        double distance = Math.abs(x - target.x);
        if (distance < 100) {
            target.takeDamage(15);
            stamina -= 15;
        }
    }
    
    public void jump() {
        if (!isJumping) {
            velocityY = -12;
            isJumping = true;
        }
    }
    
    // Getters e Setters
    public double getX() { return x; }
    public double getY() { return y; }
    public double getHealth() { return health; }
    public void setHealth(double h) { health = h; }
    public boolean isAlive() { return health > 0; }
    public void setVelocityX(double v) { velocityX = v; }
    public void setDirection(int d) { direction = d; }
    public void setBlocking(boolean b) { isBlocking = b; }
    public boolean isJumping() { return isJumping; }
}

/**
 * Classe GameState gerencia o estado do jogo
 */
class GameState {
    private Fighter player;
    private Fighter enemy;
    private int round = 1;
    private int score = 0;
    private int enemyLevel = 1;
    private boolean isGameRunning = true;
    
    public GameState(Fighter player, Fighter enemy) {
        this.player = player;
        this.enemy = enemy;
    }
    
    public void endGame(boolean playerWon) {
        isGameRunning = false;
        if (playerWon) {
            System.out.println("Parabéns! Você venceu!");
        } else {
            System.out.println("Você foi derrotado!");
        }
    }
    
    public void nextRound() {
        round++;
        enemyLevel++;
        score += 100 * enemyLevel;
    }
    
    // Getters
    public int getRound() { return round; }
    public int getScore() { return score; }
    public int getEnemyLevel() { return enemyLevel; }
    public boolean isGameRunning() { return isGameRunning; }
}
