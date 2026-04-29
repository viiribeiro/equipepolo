#include <stdio.h>
#include <math.h>
#include <stdlib.h>

// Estrutura do Personagem para cálculos em C
typedef struct {
    float x;
    float y;
    float health;
    float maxHealth;
    float damage;
    float stamina;
    int level;
} Fighter;

// Cálculo de dano com base em distância
float calculateDamage(Fighter *attacker, Fighter *defender, float distance) {
    float baseDamage = attacker->damage;
    
    // Reduz dano com distância
    float distancePenalty = 1.0f - (distance / 200.0f);
    if (distancePenalty < 0.3f) distancePenalty = 0.3f;
    
    // Bônus por nível
    float levelBonus = 1.0f + (attacker->level * 0.1f);
    
    // Cálculo final
    float finalDamage = baseDamage * distancePenalty * levelBonus;
    
    // Variação aleatória
    finalDamage *= (0.8f + (rand() % 40) / 100.0f);
    
    return finalDamage;
}

// Verificar colisão entre hitbox
int checkCollision(float x1, float y1, float w1, float h1,
                   float x2, float y2, float w2, float h2) {
    return !(x1 + w1 < x2 || x2 + w2 < x1 ||
             y1 + h1 < y2 || y2 + h2 < y1);
}

// Calcular distância entre dois pontos
float calculateDistance(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrt(dx * dx + dy * dy);
}

// Calcular trajetória de pulo
float calculateJumpTrajectory(float time, float initialVelocity) {
    float gravity = 9.8f;
    return initialVelocity * time - 0.5f * gravity * time * time;
}

// Calcular multiplicador de combo
float getComboMultiplier(int comboCount, int maxCombo) {
    float multiplier = 1.0f + (float)comboCount / maxCombo;
    return multiplier > 3.0f ? 3.0f : multiplier;
}

// Sistema de IA - Calcular próxima ação
int getAIAction(Fighter *ai, Fighter *player, float distance) {
    float aggressiveness = 0.3f + (ai->level * 0.1f);
    
    // 0 = idle, 1 = punch, 2 = kick, 3 = block, 4 = move
    if (distance > 150.0f) {
        return 4; // Mover-se
    }
    
    float random = rand() % 100 / 100.0f;
    
    if (random < aggressiveness * 0.4f) {
        return 1; // Soco
    } else if (random < aggressiveness * 0.7f) {
        return 2; // Chute
    } else if (random < aggressiveness) {
        return 3; // Bloqueio
    }
    
    return 0; // Idle
}

// Função para simular round do jogo
void simulateRound(Fighter *player, Fighter *enemy, int numActions) {
    printf("=== Simulação de Round ===\n");
    printf("Jogador HP: %.1f | Inimigo HP: %.1f\n\n", player->health, enemy->health);
    
    for (int i = 0; i < numActions; i++) {
        float distance = calculateDistance(player->x, player->y, 
                                          enemy->x, enemy->y);
        
        // IA do inimigo
        int enemyAction = getAIAction(enemy, player, distance);
        
        // Simular ataques
        if (enemyAction == 1) {
            float damage = calculateDamage(enemy, player, distance);
            player->health -= damage;
            printf("Inimigo usou SOCO! Dano: %.1f\n", damage);
        } else if (enemyAction == 2) {
            float damage = calculateDamage(enemy, player, distance) * 1.5f;
            player->health -= damage;
            printf("Inimigo usou CHUTE! Dano: %.1f\n", damage);
        }
        
        if (player->health < 0) player->health = 0;
        
        printf("Saúde do Jogador: %.1f\n\n", player->health);
        
        if (player->health <= 0) {
            printf("Jogador foi derrotado!\n");
            break;
        }
    }
}

int main() {
    printf("=================================\n");
    printf("  MOTOR DE FÍSICA - JOGO DE LUTA\n");
    printf("=================================\n\n");
    
    // Criar personagens para teste
    Fighter player = {100, 300, 100, 100, 10, 100, 1};
    Fighter enemy = {700, 300, 100, 100, 10, 100, 1};
    
    printf("Teste de cálculos de física:\n\n");
    
    // Teste 1: Distância
    float distance = calculateDistance(player.x, player.y, enemy.x, enemy.y);
    printf("Distância entre personagens: %.2f pixels\n", distance);
    
    // Teste 2: Dano
    float damage = calculateDamage(&player, &enemy, distance);
    printf("Dano calculado do jogador: %.2f\n", damage);
    
    // Teste 3: Colisão
    int collision = checkCollision(100, 300, 50, 80, 700, 300, 50, 80);
    printf("Colisão detectada: %s\n", collision ? "Sim" : "Não");
    
    // Teste 4: Trajetória de pulo
    printf("\nTrajetória de pulo (tempo em frames):\n");
    for (float t = 0; t <= 1.2f; t += 0.2f) {
        float height = calculateJumpTrajectory(t, 12.0f);
        printf("  t=%.1f: altura=%.2f\n", t, height);
    }
    
    // Teste 5: Multiplicador de combo
    printf("\nMultiplicadores de combo:\n");
    for (int combo = 1; combo <= 10; combo++) {
        float mult = getComboMultiplier(combo, 5);
        printf("  Combo %d: %.2fx\n", combo, mult);
    }
    
    printf("\n=================================\n");
    printf("Testes de física completados!\n");
    printf("=================================\n");
    
    return 0;
}
