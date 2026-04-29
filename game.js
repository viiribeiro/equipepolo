// Classe do Personagem
class Fighter {
    constructor(x, y, isPlayer = false) {
        this.x = x;
        this.y = y;
        this.width = 50;
        this.height = 80;
        this.velocityX = 0;
        this.velocityY = 0;
        this.isPlayer = isPlayer;
        
        // Stats
        this.maxHealth = 100;
        this.health = 100;
        this.maxStamina = 100;
        this.stamina = 100;
        this.damage = 10;
        this.range = 50;
        
        // Estados
        this.isJumping = false;
        this.isBlocking = false;
        this.isAttacking = false;
        this.attackType = null;
        this.lastAttackTime = 0;
        this.attackCooldown = 300;
        this.direction = 1; // 1 = direita, -1 = esquerda
        
        // Animação
        this.animationFrame = 0;
        this.currentAnimation = 'idle';
        this.animationSpeed = 5;
        this.animationCounter = 0;
    }

    update() {
        // Aplicar gravidade
        this.velocityY += 0.5;
        if (this.velocityY > 10) this.velocityY = 10;

        // Atualizar posição
        this.x += this.velocityX;
        this.y += this.velocityY;

        // Colisão com o chão
        if (this.y + this.height >= canvas.height) {
            this.y = canvas.height - this.height;
            this.velocityY = 0;
            this.isJumping = false;
        }

        // Limites horizontais
        if (this.x < 0) this.x = 0;
        if (this.x + this.width > canvas.width) this.x = canvas.width - this.width;

        // Desaceleração natural (fricção)
        this.velocityX *= 0.9;

        // Regeneração de stamina
        if (this.stamina < this.maxStamina) {
            this.stamina += 0.3;
        }

        this.updateAnimation();
    }

    updateAnimation() {
        this.animationCounter++;
        if (this.animationCounter >= this.animationSpeed) {
            this.animationCounter = 0;
            this.animationFrame = (this.animationFrame + 1) % 4;
        }
    }

    draw(ctx) {
        ctx.save();
        
        // Flipar sprite se virado para esquerda
        if (this.direction === -1) {
            ctx.scale(-1, 1);
            ctx.translate(-this.x * 2 - this.width, 0);
        }

        // Desenhar corpo
        ctx.fillStyle = this.isPlayer ? '#00ff00' : '#ff4444';
        ctx.shadowColor = this.isPlayer ? 'rgba(0, 255, 0, 0.5)' : 'rgba(255, 68, 68, 0.5)';
        ctx.shadowBlur = 10;
        ctx.fillRect(this.x, this.y, this.width, this.height);

        // Desenhar cabeça
        ctx.fillRect(this.x + 10, this.y - 15, 30, 25);

        // Desenhar olhos se atacando
        if (this.isAttacking) {
            ctx.fillStyle = '#ffff00';
            ctx.beginPath();
            ctx.arc(this.x + 18, this.y - 8, 4, 0, Math.PI * 2);
            ctx.fill();
            ctx.beginPath();
            ctx.arc(this.x + 32, this.y - 8, 4, 0, Math.PI * 2);
            ctx.fill();
        }

        // Desenhar bloqueio
        if (this.isBlocking) {
            ctx.strokeStyle = '#ffff00';
            ctx.lineWidth = 3;
            ctx.strokeRect(this.x - 10, this.y - 5, this.width + 20, this.height + 10);
        }

        ctx.restore();

        // Desenhar HP acima do personagem
        ctx.fillStyle = '#fff';
        ctx.font = 'bold 12px Arial';
        ctx.textAlign = 'center';
        ctx.fillText(Math.ceil(this.health) + 'HP', this.x + this.width / 2, this.y - 20);

        // Efeito que bate se bloqueando
        if (this.isBlocking) {
            ctx.fillStyle = 'rgba(255, 255, 0, 0.3)';
            ctx.fillRect(this.x - 10, this.y - 5, this.width + 20, this.height + 10);
        }
    }

    takeDamage(amount) {
        if (this.isBlocking) {
            amount *= 0.3; // Reduz dano ao 30%
        }
        this.health -= amount;
        if (this.health < 0) this.health = 0;
    }

    isAlive() {
        return this.health > 0;
    }

    getDistance(otherFighter) {
        const dx = this.x - otherFighter.x;
        return Math.abs(dx);
    }

    canAttack() {
        return Date.now() - this.lastAttackTime > this.attackCooldown && this.isAlive();
    }

    punch(target) {
        if (!this.canAttack()) return;
        
        const distance = this.getDistance(target);
        if (distance < this.range + 20) {
            target.takeDamage(this.damage);
            this.lastAttackTime = Date.now();
            this.isAttacking = true;
            this.stamina -= 10;
            return true;
        }
        return false;
    }

    kick(target) {
        if (!this.canAttack()) return;
        
        const distance = this.getDistance(target);
        if (distance < this.range + 40) {
            target.takeDamage(this.damage * 1.5);
            this.lastAttackTime = Date.now();
            this.isAttacking = true;
            this.stamina -= 15;
            return true;
        }
        return false;
    }

    reset() {
        this.velocityX = 0;
        this.velocityY = 0;
        this.isAttacking = false;
        this.isBlocking = false;
    }
}

// Sistema do Jogo
let canvas = document.getElementById('gameCanvas');
let ctx = canvas.getContext('2d');

let gameState = {
    player: new Fighter(100, canvas.height - 80, true),
    enemy: new Fighter(canvas.width - 150, canvas.height - 80, false),
    isGameRunning: true,
    round: 1,
    score: 0,
    comboCount: 0,
    comboTimeout: null,
    enemyLevel: 1,
    gameMode: 'playing' // 'playing', 'playerWon', 'playerLost'
};

// Controles do teclado
let keys = {};
window.addEventListener('keydown', (e) => {
    keys[e.key.toLowerCase()] = true;
    
    // Ações especiais
    if (e.key.toLowerCase() === 'r' && !gameState.isGameRunning) {
        location.reload();
    }
});

window.addEventListener('keyup', (e) => {
    keys[e.key.toLowerCase()] = false;
});

// Input do jogador
function handlePlayerInput() {
    const player = gameState.player;
    const speed = 5;

    // Movimento esquerda/direita
    if (keys['a']) {
        player.velocityX = -speed;
        player.direction = -1;
    } else if (keys['d']) {
        player.velocityX = speed;
        player.direction = 1;
    }

    // Pulo
    if (keys['w'] && !player.isJumping && player.y >= canvas.height - 80) {
        player.velocityY = -12;
        player.isJumping = true;
    }

    // Bloqueio
    player.isBlocking = keys[' '];

    // Soco (K)
    if (keys['k']) {
        if (player.punch(gameState.enemy)) {
            updateCombo();
        }
        keys['k'] = false;
    }

    // Chute (L)
    if (keys['l']) {
        if (player.kick(gameState.enemy)) {
            updateCombo();
        }
        keys['l'] = false;
    }
}

// IA inimiga
function updateEnemyAI() {
    const enemy = gameState.enemy;
    const player = gameState.player;
    const distance = enemy.getDistance(player);
    const aggressiveness = 0.3 + (gameState.enemyLevel * 0.1);
    const positionDifference = player.x - enemy.x;

    if (!player.isAlive()) return;

    // Estratégia de aproximação
    if (distance > 150) {
        if (positionDifference > 20) {
            enemy.velocityX = 3 + gameState.enemyLevel;
            enemy.direction = 1;
        } else if (positionDifference < -20) {
            enemy.velocityX = -3 - gameState.enemyLevel;
            enemy.direction = -1;
        }
    }

    // Combate
    if (distance < 150) {
        const randomAction = Math.random();

        if (randomAction < aggressiveness * 0.4) {
            enemy.punch(player);
        } else if (randomAction < aggressiveness * 0.7) {
            enemy.kick(player);
        } else if (randomAction < aggressiveness) {
            enemy.isBlocking = true;
        } else {
            enemy.isBlocking = false;
        }

        // Pular ocasionalmente
        if (Math.random() < aggressiveness * 0.2 && !enemy.isJumping && enemy.y >= canvas.height - 80) {
            enemy.velocityY = -12;
            enemy.isJumping = true;
        }
    }

    enemy.isBlocking = Math.random() < aggressiveness * 0.15 && distance < 100;
}

// Sistema de Combo
function updateCombo() {
    gameState.comboCount++;
    showComboCounter();

    if (gameState.comboTimeout) clearTimeout(gameState.comboTimeout);
    gameState.comboTimeout = setTimeout(() => {
        gameState.comboCount = 0;
    }, 2000);
}

function showComboCounter() {
    if (gameState.comboCount > 1) {
        const combo = document.getElementById('combo-counter');
        combo.classList.remove('hidden');
        document.getElementById('combo-count').textContent = gameState.comboCount;
    }
}

// Atualizar pontuação
function updateScore() {
    gameState.score += gameState.comboCount > 1 ? gameState.comboCount * 10 : 5;
    document.getElementById('player-score').textContent = gameState.score;
}

// Verificar condições de vitória/derrota
function checkGameStatus() {
    const player = gameState.player;
    const enemy = gameState.enemy;

    if (!player.isAlive()) {
        endGame(false, 'Você foi derrotado!');
    } else if (!enemy.isAlive()) {
        gameState.enemyLevel += 1;
        gameState.round += 1;
        
        // Animar vitória
        gameState.score += 100 * gameState.enemyLevel;
        
        // Reiniciar para próximo round
        setTimeout(() => {
            resetForNewRound();
        }, 1000);
    }
}

// Reset para novo round
function resetForNewRound() {
    gameState.player.health = gameState.player.maxHealth;
    gameState.player.stamina = gameState.player.maxStamina;
    gameState.enemy.health = gameState.enemy.maxHealth * (1 + gameState.enemyLevel * 0.2);
    gameState.enemy.maxHealth = gameState.enemy.health;
    gameState.enemy.damage = 10 * (1 + gameState.enemyLevel * 0.15);
    
    gameState.player.reset();
    gameState.enemy.reset();
    gameState.comboCount = 0;

    if (gameState.enemyLevel > 10) {
        endGame(true, 'Você é um mestre lutador!');
    }
}

// Fim de jogo
function endGame(playerWon, message) {
    gameState.isGameRunning = false;
    gameState.gameMode = playerWon ? 'playerWon' : 'playerLost';

    const gameOverScreen = document.getElementById('game-over-screen');
    const gameOverTitle = document.getElementById('game-over-title');
    const gameOverMessage = document.getElementById('game-over-message');
    const finalScore = document.getElementById('final-score');
    const finalLevel = document.getElementById('final-level');

    if (playerWon) {
        gameOverTitle.textContent = '🎉 VITÓRIA! 🎉';
        gameOverTitle.style.color = '#00ff00';
    } else {
        gameOverTitle.textContent = '💀 DERROTA 💀';
        gameOverTitle.style.color = '#ff4444';
    }

    gameOverMessage.textContent = message;
    finalScore.textContent = gameState.score;
    finalLevel.textContent = gameState.enemyLevel;
    gameOverScreen.classList.remove('hidden');
}

// Renderização
function render() {
    // Limpar canvas
    ctx.clearRect(0, 0, canvas.width, canvas.height);

    // Desenhar cenário
    ctx.fillStyle = '#6b7b3d';
    ctx.fillRect(0, canvas.height - 30, canvas.width, 30);

    // Desenhar personagens
    gameState.player.draw(ctx);
    gameState.enemy.draw(ctx);

    // Desenhar efeitos de ataque
    if (gameState.player.isAttacking) {
        ctx.strokeStyle = 'rgba(0, 255, 0, 0.5)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(gameState.player.x + gameState.player.width, gameState.player.y + 30, 30, 0, Math.PI * 2);
        ctx.stroke();
    }

    if (gameState.enemy.isAttacking) {
        ctx.strokeStyle = 'rgba(255, 68, 68, 0.5)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(gameState.enemy.x, gameState.enemy.y + 30, 30, 0, Math.PI * 2);
        ctx.stroke();
    }
}

// Atualizar UI
function updateUI() {
    // Player
    document.getElementById('player-hp').textContent = Math.ceil(gameState.player.health);
    const playerHealthPercentage = (gameState.player.health / gameState.player.maxHealth) * 100;
    document.getElementById('player-health').style.width = playerHealthPercentage + '%';

    // Enemy
    document.getElementById('enemy-hp').textContent = Math.ceil(gameState.enemy.health);
    const enemyHealthPercentage = (gameState.enemy.health / gameState.enemy.maxHealth) * 100;
    document.getElementById('enemy-health').style.width = enemyHealthPercentage + '%';

    // Informações
    document.getElementById('round').textContent = gameState.round;
    document.getElementById('player-score').textContent = gameState.score;
    document.getElementById('enemy-level').textContent = gameState.enemyLevel;
}

// Loop principal
function gameLoop() {
    if (gameState.isGameRunning) {
        handlePlayerInput();
        updateEnemyAI();

        gameState.player.update();
        gameState.enemy.update();

        checkGameStatus();
        updateScore();
        updateUI();
    }

    render();
    requestAnimationFrame(gameLoop);
}

// Iniciar jogo
gameLoop();
