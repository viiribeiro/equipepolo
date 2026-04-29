/*
 * INTEGRAÇÃO C + JAVASCRIPT
 * 
 * Este arquivo demonstra como o código C pode ser integrado com JavaScript
 * para otimizar cálculos de física e engine do jogo.
 * 
 * Métodos de Integração:
 * 1. WebAssembly (WASM) - Recomendado para produção
 * 2. Node.js Native Addon - Para servidor Node.js
 * 3. Simulação em JavaScript puro (Implementado)
 */

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ======================================
   ESTRUTURAS COMPARTILHADAS
   ====================================== */

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float width;
    float height;
    float health;
    float maxHealth;
    float damage;
    float stamina;
    int level;
    int direction; // 1 ou -1
    int isBlocking;
} CharacterState;

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float damage;
    int active;
} ProjectileState;

/* ======================================
   FUNÇÕES DE FÍSICA
   ====================================== */

/**
 * Calcular nova posição com base em velocidade e tempo
 */
void updatePosition(CharacterState* character, float deltaTime, 
                    float screenWidth, float screenHeight, float gravity) {
    // Atualizar velocidade Y (gravidade)
    character->vy += gravity * deltaTime;
    if (character->vy > 10.0f) character->vy = 10.0f;
    
    // Atualizar posição
    character->x += character->vx * deltaTime;
    character->y += character->vy * deltaTime;
    
    // Colisão com o chão
    if (character->y + character->height >= screenHeight) {
        character->y = screenHeight - character->height;
        character->vy = 0.0f;
    }
    
    // Limites horizontais
    if (character->x < 0) character->x = 0;
    if (character->x + character->width > screenWidth) 
        character->x = screenWidth - character->width;
    
    // Fricção
    character->vx *= 0.9f;
}

/**
 * Aplicar fricção para desaceleração natural
 */
float applyFriction(float velocity, float frictionCoefficient) {
    return velocity * (1.0f - frictionCoefficient);
}

/**
 * Calcular distância euclidiana entre dois pontos
 */
float getDistance(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrtf(dx * dx + dy * dy);
}

/**
 * Verificar colisão AABB (Axis-Aligned Bounding Box)
 */
int checkAABBCollision(CharacterState* a, CharacterState* b) {
    return !(a->x + a->width < b->x || 
             b->x + b->width < a->x ||
             a->y + a->height < b->y || 
             b->y + b->height < a->y);
}

/**
 * Calcular dano com modificadores
 */
float calculateDamage(CharacterState* attacker, CharacterState* defender,
                     float baseDistance, float maxDistance) {
    float damage = attacker->damage;
    
    // Modificador de distância
    float distanceModifier = 1.0f - (baseDistance / maxDistance);
    if (distanceModifier < 0.3f) distanceModifier = 0.3f;
    
    // Bônus de nível
    float levelBonus = 1.0f + (attacker->level * 0.1f);
    
    // Dano base com modificadores
    float finalDamage = damage * distanceModifier * levelBonus;
    
    // Variação aleatória (±20%)
    float variance = 0.8f + (rand() % 40) / 100.0f;
    finalDamage *= variance;
    
    return finalDamage;
}

/**
 * Aplicar dano com bloqueio
 */
void applyDamage(CharacterState* defender, float damage) {
    if (defender->isBlocking) {
        damage *= 0.3f; // Bloqueio reduz a 30%
    }
    defender->health -= damage;
    if (defender->health < 0.0f) defender->health = 0.0f;
}

/* ======================================
   FUNÇÕES DE FÍSICA AVANÇADA
   ====================================== */

/**
 * Calcular trajetória de pulo parabólica
 */
float calculateJumpHeight(float time, float initialVelocity, float gravity) {
    return initialVelocity * time - 0.5f * gravity * time * time;
}

/**
 * Calcular tempo de voo (tempo until ground)
 */
float calculateFlightTime(float initialVelocity, float gravity) {
    if (initialVelocity >= 0) return 0.0f;
    return -2.0f * initialVelocity / gravity;
}

/**
 * Calcular velocidade após cair por uma altura
 */
float calculateVelocityAfterFall(float height, float gravity) {
    return sqrtf(2.0f * gravity * height);
}

/**
 * Interpolação linear (LERP)
 */
float lerp(float from, float to, float t) {
    return from + (to - from) * t;
}

/**
 * Interpolação suave (SMOOTHSTEP)
 */
float smoothstep(float edge0, float edge1, float x) {
    float t = (x - edge0) / (edge1 - edge0);
    if (t < 0.0f) return 0.0f;
    if (t > 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

/* ======================================
   FUNÇÕES DE IA
   ====================================== */

/**
 * Determinar ação de IA: 0=idle, 1=punch, 2=kick, 3=block, 4=move
 */
int getAIAction(CharacterState* ai, CharacterState* player, float distance) {
    float aggressiveness = 0.3f + (ai->level * 0.1f);
    
    if (distance > 150.0f) {
        return 4; // Mover-se em direção ao jogador
    }
    
    float random = rand() / (float)RAND_MAX;
    
    if (random < aggressiveness * 0.4f) {
        return 1; // Soco
    } else if (random < aggressiveness * 0.7f) {
        return 2; // Chute
    } else if (random < aggressiveness) {
        return 3; // Bloqueio
    }
    
    return 0; // Idle
}

/**
 * Calcular direção ótima de movimento
 */
int getOptimalDirection(float aiX, float playerX) {
    if (playerX > aiX + 30) return 1;   // Mover direita
    if (playerX < aiX - 30) return -1;  // Mover esquerda
    return 0;                            // Parar
}

/* ======================================
   FUNÇÕES DE PONTUAÇÃO E GAMEPLAY
   ====================================== */

/**
 * Calcular multiplicador de combo
 */
float getComboMultiplier(int comboCount, int maxCombo) {
    float multiplier = 1.0f + (comboCount / (float)maxCombo);
    return multiplier > 3.0f ? 3.0f : multiplier;
}

/**
 * Calcular pontos de ataque
 */
int calculateAttackScore(int attackType, int comboCount) {
    int baseScore = 0;
    switch (attackType) {
        case 1: baseScore = 5; break;   // Soco
        case 2: baseScore = 7; break;   // Chute
        default: baseScore = 0;
    }
    
    float multiplier = getComboMultiplier(comboCount, 5);
    return (int)(baseScore * multiplier);
}

/**
 * Calcular bônus de dificuldade
 */
int getDifficultyBonus(int level) {
    return 100 * level;
}

/* ======================================
   FUNÇÕES DE UTILIDADE
   ====================================== */

/**
 * Clamp um valor entre min e max
 */
float clamp(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

/**
 * Gerar número aleatório entre 0 e 1
 */
float randomFloat() {
    return rand() / (float)RAND_MAX;
}

/**
 * Gerar número aleatório entre min e max
 */
float randomRange(float min, float max) {
    return min + randomFloat() * (max - min);
}

/**
 * Fazer debug: imprimir estado do personagem
 */
void debugPrintCharacter(const char* name, CharacterState* character) {
    printf("\n[%s]\n", name);
    printf("  Posição: (%.1f, %.1f)\n", character->x, character->y);
    printf("  Velocidade: (%.1f, %.1f)\n", character->vx, character->vy);
    printf("  Saúde: %.1f/%.1f\n", character->health, character->maxHealth);
    printf("  Stamina: %.1f\n", character->stamina);
    printf("  Nível: %d\n", character->level);
    printf("  Bloqueando: %s\n", character->isBlocking ? "Sim" : "Não");
}

/* ======================================
   SIMULAÇÃO DE ROUND
   ====================================== */

/**
 * Simular um round completo
 */
void simulateRound(CharacterState* player, CharacterState* enemy, int duration) {
    printf("\n=== SIMULAÇÃO DE ROUND ===\n");
    printf("Duração: %d frames\n\n", duration);
    
    for (int frame = 0; frame < duration; frame++) {
        float deltaTime = 1.0f / 60.0f; // 60 FPS
        float distance = getDistance(player->x, player->y, enemy->x, enemy->y);
        
        // Calcular ação de IA
        int action = getAIAction(enemy, player, distance);
        
        // Executar ação
        if (action == 1 || action == 2) {
            float baseDamage = (action == 1) ? enemy->damage : enemy->damage * 1.5f;
            float damage = calculateDamage(enemy, player, distance, 100.0f);
            applyDamage(player, damage);
            printf("Frame %3d: Inimigo %s! Dano: %.1f (HP Jogador: %.1f)\n", 
                   frame, action == 1 ? "Socou" : "Chutou", damage, player->health);
        } else if (action == 4) {
            int dir = getOptimalDirection(enemy->x, player->x);
            enemy->vx = dir * 3.0f;
        }
        
        // Atualizar física
        updatePosition(player, deltaTime, 800, 500, 9.8f);
        updatePosition(enemy, deltaTime, 800, 500, 9.8f);
        
        if (player->health <= 0) {
            printf("\nJogador derrotado no frame %d!\n", frame);
            break;
        }
    }
    
    printf("\n=== FIM DA SIMULAÇÃO ===\n");
    debugPrintCharacter("Jogador Final", player);
    debugPrintCharacter("Inimigo Final", enemy);
}

/* ======================================
   MAIN - TESTES E EXEMPLOS
   ====================================== */

int main(int argc, char* argv[]) {
    printf("╔════════════════════════════════════════════╗\n");
    printf("║  MOTOR DE FÍSICA - LUTA DE CAMPEÕES       ║\n");
    printf("║  Versão em C Puro                          ║\n");
    printf("╚════════════════════════════════════════════╝\n\n");
    
    srand(42); // Seed para reprodutibilidade
    
    // Criar personagens
    CharacterState player = {
        100, 400, 0, 0, 50, 80, 100, 100, 10, 100, 1, 1, 0
    };
    
    CharacterState enemy = {
        700, 400, 0, 0, 50, 80, 100, 100, 10, 100, 1, -1, 0
    };
    
    printf("1. TESTES DE FÍSICA\n");
    printf("═══════════════════\n\n");
    
    // Teste 1: Distância
    float distance = getDistance(player.x, player.y, enemy.x, enemy.y);
    printf("Distância entre personagens: %.2f pixels\n", distance);
    
    // Teste 2: Dano
    float damage = calculateDamage(&player, &enemy, distance, 200.0f);
    printf("Dano calculado: %.2f\n", damage);
    
    // Teste 3: Colisão
    player.x = 500; enemy.x = 540;
    player.width = 50; enemy.width = 50;
    int collision = checkAABBCollision(&player, &enemy);
    printf("Colisão AABB: %s\n\n", collision ? "SIM" : "NÃO");
    
    // Reset posição
    player.x = 100; enemy.x = 700;
    
    // Teste 4: Trajetória de pulo
    printf("2. TRAJETÓRIA DE PULO\n");
    printf("═════════════════════\n");
    printf("Alturas em um pulo (velocidade inicial: -12):\n");
    for (float t = 0; t <= 1.2f; t += 0.2f) {
        float height = calculateJumpHeight(t, -12.0f, 9.8f);
        printf("  t=%.1f: altura=%.2f\n", t, height);
    }
    printf("\n");
    
    // Teste 5: Combos
    printf("3. SISTEMA DE COMBOS\n");
    printf("════════════════════\n");
    for (int combo = 1; combo <= 10; combo++) {
        float mult = getComboMultiplier(combo, 5);
        int score = calculateAttackScore(1, combo);
        printf("  Combo %2d: %.2fx multiplicador | Pontos: %d\n", combo, mult, score);
    }
    printf("\n");
    
    // Teste 6: Pontuação por dificuldade
    printf("4. BÔNUS POR DIFICULDADE\n");
    printf("════════════════════════\n");
    for (int level = 1; level <= 5; level++) {
        int bonus = getDifficultyBonus(level);
        printf("  Nível %d: +%d pontos por vitória\n", level, bonus);
    }
    printf("\n");
    
    // Teste 7: Simulação de Round
    printf("5. SIMULAÇÃO DE ROUND\n");
    printf("═════════════════════\n");
    
    // Reset stats para simulação
    player.health = 100;
    player.x = 100;
    enemy.health = 100;
    enemy.x = 700;
    
    simulateRound(&player, &enemy, 20);
    
    printf("\n╔════════════════════════════════════════════╗\n");
    printf("║         TESTES CONCLUÍDOS COM ÊXITO        ║\n");
    printf("╚════════════════════════════════════════════╝\n");
    
    return 0;
}

/* 
 * COMO COMPILAR:
 * 
 * Linux/Mac:
 *   gcc physics_engine.c -o physics_engine -lm
 *   ./physics_engine
 * 
 * Windows (MinGW):
 *   gcc physics_engine.c -o physics_engine.exe -lm
 *   physics_engine.exe
 * 
 * Windows (MSVC):
 *   cl physics_engine.c
 *   physics_engine.exe
 * 
 * 
 * CONVERSÃO PARA WEBASSEMBLY:
 * 
 * Com Emscripten:
 *   emcc physics_engine.c -o physics_engine.js -s WASM=1
 * 
 * No HTML (index.html):
 *   <script async src="physics_engine.js"></script>
 *   <script>
 *     Module.onRuntimeInitialized = () => {
 *       // Usar funções C direto:
 *       const distance = Module._getDistance(100, 300, 700, 300);
 *       console.log("Distância:", distance);
 *     };
 *   </script>
 */
