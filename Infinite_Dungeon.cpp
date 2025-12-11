#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <ctime>
#include <algorithm>
#include <queue>
#include <unordered_map>

int randomInt(int low, int high) {
    static std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));
    std::uniform_int_distribution<int> dist(low, high);
    return dist(rng);
}

bool randomChancePercent(int percent) {
    return randomInt(1, 100) <= percent;
}

enum class WeaponCategory {
    Melee,
    Ranged
};

struct Weapon {
    std::string name;
    WeaponCategory category;
    int damage;
    int durability;
};

struct Potion {
    std::string name;
    int healAmount;
};

struct Player {
    int hp = 10;
    int maxHp = 10;
    int coins = 0;
    std::vector<Weapon> weapons;
    int equippedIndex = 0;
    std::vector<Potion> potions;
};

struct Enemy {
    int hp;
    int maxHp;
    int minDamage;
    int maxDamage;
    bool flying;
};

struct ShopItem {
    std::string type;
    Weapon weapon;
    Potion potion;
    int price;
};

enum class BossAbility {
    DropWeapon,
    StealPotions,
    LockWeapon
};

struct Boss {
    Enemy enemy;
    BossAbility ability;
};

struct MetaUpgrades {
    int extraMaxHp = 0;
    bool enchantWeapons = false;
    int skipEncounterChance = 0;
    int maxWeaponSlots = 3;
};

struct SkillNode {
    std::string name;
    std::string description;
    std::vector<SkillNode*> children;
};

struct Room {
    int id;
    std::string name;
    std::vector<int> neighbors;
};

struct MapStep {
    int number;
    bool specialOffered;
    bool choseSpecial;
    std::string specialType;
    std::vector<std::string> loot;
};

std::unordered_map<std::string, Weapon> weaponDatabase;
SkillNode* skillRoot = nullptr;
std::vector<Room> world;
std::vector<MapStep> encounterMap;
MapStep* currentStep = nullptr;

void logLoot(const std::string& name) {
    if (currentStep) {
        currentStep->loot.push_back(name);
    }
}

void setupWorld() {
    world.clear();
    world.push_back({0, "Entrance", {1}});
    world.push_back({1, "Hallway", {0, 2, 3}});
    world.push_back({2, "Arena", {1}});
    world.push_back({3, "Market", {1, 4}});
    world.push_back({4, "Boss Lair", {3}});
}

std::vector<int> bfsPath(int start, int goal) {
    std::vector<int> prev(world.size(), -1);
    std::vector<bool> visited(world.size(), false);
    std::queue<int> q;
    visited[start] = true;
    q.push(start);
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        if (v == goal) break;
        for (int nb : world[v].neighbors) {
            if (!visited[nb]) {
                visited[nb] = true;
                prev[nb] = v;
                q.push(nb);
            }
        }
    }
    std::vector<int> path;
    if (!visited[goal]) return path;
    for (int at = goal; at != -1; at = prev[at]) {
        path.push_back(at);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

void printWorldPath() {
    if (world.empty()) return;
    std::vector<int> path = bfsPath(0, (int)world.size() - 1);
    if (path.empty()) {
        std::cout << "No path from Entrance to Boss Lair in the graph.\n";
        return;
    }
    std::cout << "Sample BFS path from Entrance to Boss Lair:\n";
    for (size_t i = 0; i < path.size(); ++i) {
        std::cout << "  " << world[path[i]].name;
        if (i + 1 < path.size()) std::cout << " ->";
        std::cout << "\n";
    }
}

void buildSkillTree() {
    skillRoot = new SkillNode{"Root", "Skill tree root", {}};
    SkillNode* enchant = new SkillNode{"Enchant", "Enchant weapons (+2 damage)", {}};
    SkillNode* extraHP = new SkillNode{"Extra HP", "+1 max HP permanently", {}};
    SkillNode* skipEnc = new SkillNode{"Skip Encounters", "+10% encounter skip chance", {}};
    SkillNode* invSlot = new SkillNode{"Inventory Slot", "+1 max weapon slot", {}};
    skillRoot->children.push_back(enchant);
    skillRoot->children.push_back(extraHP);
    skillRoot->children.push_back(skipEnc);
    skillRoot->children.push_back(invSlot);
}

void printSkillTree(SkillNode* node, int depth = 0) {
    if (!node) return;
    for (int i = 0; i < depth; ++i) std::cout << "  ";
    std::cout << "- " << node->name << ": " << node->description << "\n";
    for (SkillNode* child : node->children) {
        printSkillTree(child, depth + 1);
    }
}

void setupWeaponDatabase(const MetaUpgrades& meta) {
    weaponDatabase.clear();
    auto addWeapon = [&](const std::string& name, WeaponCategory cat, int baseDmg, int baseDur) {
        int dmg = baseDmg + (meta.enchantWeapons ? 2 : 0);
        weaponDatabase[name] = {name, cat, dmg, baseDur};
    };
    addWeapon("Sword", WeaponCategory::Melee, 4, 8);
    addWeapon("Axe", WeaponCategory::Melee, 5, 7);
    addWeapon("Dagger", WeaponCategory::Melee, 3, 10);
    addWeapon("Bow", WeaponCategory::Ranged, 3, 10);
    addWeapon("Crossbow", WeaponCategory::Ranged, 5, 6);
    addWeapon("Sling", WeaponCategory::Ranged, 2, 12);
}

Weapon generateRandomWeapon(bool noNegativeDamage = false) {
    if (weaponDatabase.empty()) {
        weaponDatabase["Fallback"] = {"Fallback", WeaponCategory::Melee, 3, 8};
    }
    int idx = randomInt(0, (int)weaponDatabase.size() - 1);
    auto it = weaponDatabase.begin();
    std::advance(it, idx);
    Weapon w = it->second;
    int delta = randomInt(-2, 2);
    w.damage += delta;
    if (noNegativeDamage && w.damage < 0) w.damage = 0;
    if (w.damage < -5) w.damage = -5;
    if (w.damage > 15) w.damage = 15;
    if (randomChancePercent(1)) {
        w.durability = 99;
    } else {
        w.durability = randomInt(5, 10);
    }
    return w;
}

int computeWeaponPrice(const Weapon& w) {
    int effectiveDamage = std::max(0, w.damage);
    int price = 5 + effectiveDamage * 2 + w.durability;
    if (w.durability >= 99) {
        price += 50;
    }
    return std::max(price, 1);
}

Potion generateRandomPotion() {
    int tier = randomInt(1, 3);
    Potion p;
    if (tier == 1) {
        p.name = "Small Potion";
        p.healAmount = 5;
    } else if (tier == 2) {
        p.name = "Medium Potion";
        p.healAmount = 8;
    } else {
        p.name = "Large Potion";
        p.healAmount = 12;
    }
    return p;
}

int computePotionPrice(const Potion& p) {
    int price = p.healAmount * 2;
    return std::max(price, 1);
}

Enemy generateEnemy() {
    Enemy e;
    e.maxHp = randomInt(5, 50);
    e.hp = e.maxHp;
    e.minDamage = 1 + e.maxHp / 20;
    e.maxDamage = e.minDamage + 3;
    e.flying = randomChancePercent(30);
    return e;
}

Boss generateBoss() {
    Boss b;
    b.enemy.maxHp = randomInt(10, 30);
    b.enemy.hp = b.enemy.maxHp;
    b.enemy.minDamage = 2;
    b.enemy.maxDamage = 6;
    b.enemy.flying = randomChancePercent(40);
    int roll = randomInt(1, 3);
    if (roll == 1) b.ability = BossAbility::DropWeapon;
    else if (roll == 2) b.ability = BossAbility::StealPotions;
    else b.ability = BossAbility::LockWeapon;
    return b;
}

int computeCoinDrop(const Enemy& e) {
    int baseCoins = randomInt(1, 10);
    int avgDamage = (e.minDamage + e.maxDamage) / 2;
    int bonus = e.maxHp / 10 + avgDamage;
    int total = baseCoins + bonus;
    return std::max(total, 1);
}

void printWeapon(const Weapon& w) {
    std::cout << w.name
              << " (" << (w.category == WeaponCategory::Melee ? "Melee" : "Ranged") << ") "
              << "DMG=" << w.damage
              << ", DUR=" << w.durability;
}

void showPlayerStatus(const Player& player) {
    std::cout << "HP: " << player.hp << "/" << player.maxHp
              << " | Coins: " << player.coins << "\n";
    std::cout << "Weapons:\n";
    if (player.weapons.empty()) {
        std::cout << "  (none)\n";
    } else {
        for (size_t i = 0; i < player.weapons.size(); ++i) {
            std::cout << "  [" << i << "] ";
            printWeapon(player.weapons[i]);
            if ((int)i == player.equippedIndex) std::cout << "  <- equipped";
            std::cout << "\n";
        }
    }
    std::cout << "Potions: ";
    if (player.potions.empty()) {
        std::cout << "(none)\n";
    } else {
        std::cout << "\n";
        for (size_t i = 0; i < player.potions.size(); ++i) {
            std::cout << "  [" << i << "] " << player.potions[i].name
                      << " (heal " << player.potions[i].healAmount << ")\n";
        }
    }
}

void showEnemyStatus(const Enemy& enemy) {
    std::cout << "Enemy HP: " << enemy.hp << "/" << enemy.maxHp
              << " | Type: " << (enemy.flying ? "Flying" : "Ground") << "\n";
}

void enemyAttack(Player& player, const Enemy& enemy) {
    if (enemy.hp <= 0) return;
    std::cout << "\nEnemy attacks!\n";
    if (randomChancePercent(40)) {
        std::cout << "You dodge the attack! (40% dodge chance)\n";
        return;
    }
    int dmg = randomInt(enemy.minDamage, enemy.maxDamage);
    std::cout << "Enemy hits you for " << dmg << " damage!\n";
    player.hp -= dmg;
    if (player.hp < 0) player.hp = 0;
}

void sortPotions(Player& player) {
    if (player.potions.empty()) {
        std::cout << "No potions to sort.\n";
        return;
    }
    std::cout << "\nSort potions by:\n";
    std::cout << "  1 - Name (A-Z)\n";
    std::cout << "  2 - Heal amount (high -> low)\n";
    std::cout << "> ";
    int choice;
    std::cin >> choice;
    if (choice == 1) {
        std::sort(player.potions.begin(), player.potions.end(),
                  [](const Potion& a, const Potion& b) {
                      return a.name < b.name;
                  });
    } else if (choice == 2) {
        std::sort(player.potions.begin(), player.potions.end(),
                  [](const Potion& a, const Potion& b) {
                      return a.healAmount > b.healAmount;
                  });
    } else {
        std::cout << "Invalid choice.\n";
        return;
    }
    std::cout << "Potions sorted.\n";
}

void playerAttack(Player& player, Enemy& enemy, bool& enemyAlreadyAttackedThisTurn) {
    if (player.weapons.empty()) {
        std::cout << "You have no weapons to attack with!\n";
        return;
    }
    int idx = player.equippedIndex;
    if (idx < 0 || idx >= (int)player.weapons.size()) {
        std::cout << "Invalid equipped weapon.\n";
        return;
    }
    Weapon& w = player.weapons[idx];
    if (w.durability <= 0) {
        std::cout << "Your equipped weapon is broken! You must swap to another.\n";
        return;
    }
    std::cout << "\nYou attack with ";
    printWeapon(w);
    std::cout << "\n";
    int dmg = w.damage;
    if (enemy.flying && w.category == WeaponCategory::Melee) {
        std::cout << "The enemy is flying! It strikes before you reach it.\n";
        enemyAttack(player, enemy);
        enemyAlreadyAttackedThisTurn = true;
        if (player.hp <= 0) return;
        int dealt = 0;
        if (dmg > 0) {
            dealt = (dmg + 1) / 2;
            enemy.hp -= dealt;
            std::cout << "You manage to deal " << dealt << " (half) damage back!\n";
        } else if (dmg == 0) {
            std::cout << "Your attack does no damage.\n";
        } else {
            int selfDamage = -((dmg + 1) / 2);
            player.hp -= selfDamage;
            if (player.hp < 0) player.hp = 0;
            std::cout << "Cursed weapon backlash! You take " << selfDamage << " damage.\n";
        }
    } else if (!enemy.flying && w.category == WeaponCategory::Ranged) {
        std::cout << "You fire a ranged attack at a ground enemy (half damage)...\n";
        int dealt = 0;
        if (dmg > 0) {
            dealt = (dmg + 1) / 2;
            enemy.hp -= dealt;
            std::cout << "You deal " << dealt << " (half) damage.\n";
        } else if (dmg == 0) {
            std::cout << "Your attack does no damage.\n";
        } else {
            int selfDamage = -((dmg + 1) / 2);
            player.hp -= selfDamage;
            if (player.hp < 0) player.hp = 0;
            std::cout << "The weapon is cursed! You take " << selfDamage << " damage.\n";
        }
    } else {
        if (dmg > 0) {
            enemy.hp -= dmg;
            std::cout << "You deal " << dmg << " damage.\n";
        } else if (dmg == 0) {
            std::cout << "Your attack does no damage.\n";
        } else {
            int selfDamage = -dmg;
            player.hp -= selfDamage;
            if (player.hp < 0) player.hp = 0;
            std::cout << "The weapon is cursed! You take " << selfDamage << " damage.\n";
        }
    }
    w.durability -= 1;
    if (w.durability <= 0) {
        std::string brokenName = w.name;
        std::cout << "Your " << brokenName << " breaks and is discarded!\n";
        player.weapons.erase(player.weapons.begin() + idx);
        if (player.weapons.empty()) {
            player.equippedIndex = 0;
        } else if (idx >= (int)player.weapons.size()) {
            player.equippedIndex = (int)player.weapons.size() - 1;
        }
    }
}

void swapWeapon(Player& player) {
    if (player.weapons.size() <= 1) {
        std::cout << "You have no other weapons to swap to.\n";
        return;
    }
    std::cout << "\nChoose a weapon to equip (this costs your turn):\n";
    for (size_t i = 0; i < player.weapons.size(); ++i) {
        std::cout << "  [" << i << "] ";
        printWeapon(player.weapons[i]);
        if ((int)i == player.equippedIndex) std::cout << " (currently equipped)";
        std::cout << "\n";
    }
    std::cout << "> ";
    int idx;
    std::cin >> idx;
    if (idx < 0 || idx >= (int)player.weapons.size()) {
        std::cout << "Invalid choice. No swap.\n";
        return;
    }
    player.equippedIndex = idx;
    std::cout << "You equip ";
    printWeapon(player.weapons[idx]);
    std::cout << ". (Turn used)\n";
}

void usePotion(Player& player) {
    if (player.potions.empty()) {
        std::cout << "You have no potions.\n";
        return;
    }
    std::cout << "\nChoose a potion to use:\n";
    for (size_t i = 0; i < player.potions.size(); ++i) {
        std::cout << "  [" << i << "] " << player.potions[i].name
                  << " (heal " << player.potions[i].healAmount << ")\n";
    }
    std::cout << "> ";
    int idx;
    std::cin >> idx;
    if (idx < 0 || idx >= (int)player.potions.size()) {
        std::cout << "Invalid choice.\n";
        return;
    }
    Potion p = player.potions[idx];
    player.hp += p.healAmount;
    if (player.hp > player.maxHp) player.hp = player.maxHp;
    std::cout << "You use " << p.name << " and heal " << p.healAmount
              << " HP. Current HP: " << player.hp << "\n";
    player.potions.erase(player.potions.begin() + idx);
}

void sortInventory(Player& player) {
    if (player.weapons.empty()) {
        std::cout << "No weapons to sort.\n";
        return;
    }
    std::cout << "\nSort weapons by:\n";
    std::cout << "  1 - Name (A-Z)\n";
    std::cout << "  2 - Damage (high -> low)\n";
    std::cout << "  3 - Durability (high -> low)\n";
    std::cout << "> ";
    int choice;
    std::cin >> choice;
    if (choice == 1) {
        std::sort(player.weapons.begin(), player.weapons.end(),
                  [](const Weapon& a, const Weapon& b) {
                      return a.name < b.name;
                  });
    } else if (choice == 2) {
        std::sort(player.weapons.begin(), player.weapons.end(),
                  [](const Weapon& a, const Weapon& b) {
                      return a.damage > b.damage;
                  });
    } else if (choice == 3) {
        std::sort(player.weapons.begin(), player.weapons.end(),
                  [](const Weapon& a, const Weapon& b) {
                      return a.durability > b.durability;
                  });
    } else {
        std::cout << "Invalid choice.\n";
        return;
    }
    std::cout << "Inventory sorted.\n";
    if (choice == 2) {
        std::cout << "Enter a minimum damage to search for (binary search) (-999 to skip): ";
        int target;
        std::cin >> target;
        if (target != -999) {
            int lo = 0, hi = (int)player.weapons.size() - 1, ans = -1;
            while (lo <= hi) {
                int mid = (lo + hi) / 2;
                if (player.weapons[mid].damage >= target) {
                    ans = mid;
                    hi = mid - 1;
                } else {
                    lo = mid + 1;
                }
            }
            if (ans == -1) {
                std::cout << "No weapon meets that damage.\n";
            } else {
                std::cout << "First weapon with damage >= " << target << " is at index "
                          << ans << ": ";
                printWeapon(player.weapons[ans]);
                std::cout << "\n";
            }
        }
    }
}

bool addWeaponToInventory(Player& player, const Weapon& w, const MetaUpgrades& meta) {
    if ((int)player.weapons.size() < meta.maxWeaponSlots) {
        player.weapons.push_back(w);
        std::cout << "You add it to your inventory.\n";
        logLoot(w.name);
        return true;
    } else {
        std::cout << "Your weapon inventory is full (max " << meta.maxWeaponSlots << ").\n";
        std::cout << "Do you want to replace one? (y/n): ";
        char c;
        std::cin >> c;
        if (c == 'y' || c == 'Y') {
            for (size_t i = 0; i < player.weapons.size(); ++i) {
                std::cout << "  [" << i << "] ";
                printWeapon(player.weapons[i]);
                if ((int)i == player.equippedIndex) std::cout << " (equipped)";
                std::cout << "\n";
            }
            std::cout << "Choose index to replace: ";
            int idx;
            std::cin >> idx;
            if (idx >= 0 && idx < (int)player.weapons.size()) {
                player.weapons[idx] = w;
                std::cout << "Weapon replaced.\n";
                logLoot(w.name);
                return true;
            } else {
                std::cout << "Invalid index. You leave the weapon.\n";
                return false;
            }
        } else {
            std::cout << "You leave the weapon.\n";
            return false;
        }
    }
}

void handleLoot(Player& player, const Enemy& enemy, const MetaUpgrades& meta) {
    int coins = computeCoinDrop(enemy);
    player.coins += coins;
    std::cout << "Enemy defeated! You gain " << coins << " coins.\n";
    if (currentStep) {
        currentStep->loot.push_back(std::to_string(coins) + " coins");
    }
    if (randomChancePercent(40)) {
        Weapon drop = generateRandomWeapon(false);
        std::cout << "The enemy dropped a weapon: ";
        printWeapon(drop);
        std::cout << "\n";
        addWeaponToInventory(player, drop, meta);
    } else {
        std::cout << "No weapon drop this time.\n";
    }
}

void openShop(Player& player, const MetaUpgrades& meta) {
    std::cout << "\n=== SHOP ENCOUNTER ===\n";
    std::vector<ShopItem> shopItems;
    for (int i = 0; i < 3; ++i) {
        ShopItem s;
        if (randomChancePercent(50)) {
            s.type = "weapon";
            s.weapon = generateRandomWeapon(false);
            s.price = computeWeaponPrice(s.weapon);
        } else {
            s.type = "potion";
            s.potion = generateRandomPotion();
            s.price = computePotionPrice(s.potion);
        }
        shopItems.push_back(s);
    }
    bool shopping = true;
    while (shopping) {
        std::cout << "\nYou have " << player.coins << " coins.\n";
        std::cout << "Shop offers:\n";
        for (size_t i = 0; i < shopItems.size(); ++i) {
            std::cout << "  [" << i << "] ";
            if (shopItems[i].type == "weapon") {
                printWeapon(shopItems[i].weapon);
            } else {
                std::cout << shopItems[i].potion.name
                          << " (heal " << shopItems[i].potion.healAmount << ")";
            }
            std::cout << " | Price: " << shopItems[i].price << "\n";
        }
        std::cout << "  [x] leave shop\n";
        std::cout << "Buy an item by index, or 'x' to exit: ";
        std::string choice;
        std::cin >> choice;
        if (choice == "x" || choice == "X") {
            shopping = false;
            break;
        }
        int idx;
        try {
            idx = std::stoi(choice);
        } catch (...) {
            std::cout << "Invalid input.\n";
            continue;
        }
        if (idx < 0 || idx >= (int)shopItems.size()) {
            std::cout << "Invalid index.\n";
            continue;
        }
        ShopItem item = shopItems[idx];
        if (player.coins < item.price) {
            std::cout << "You don't have enough coins.\n";
            continue;
        }
        if (item.type == "weapon") {
            std::cout << "You consider buying ";
            printWeapon(item.weapon);
            std::cout << ".\n";
            bool kept = addWeaponToInventory(player, item.weapon, meta);
            if (kept) {
                player.coins -= item.price;
                std::cout << "Purchase complete.\n";
                shopItems.erase(shopItems.begin() + idx);
            } else {
                std::cout << "You decide not to keep the weapon. No coins spent.\n";
            }
        } else {
            player.potions.push_back(item.potion);
            player.coins -= item.price;
            std::cout << "You bought a " << item.potion.name << ".\n";
            shopItems.erase(shopItems.begin() + idx);
        }
        if (shopItems.empty()) {
            std::cout << "The shop has nothing left to sell.\n";
            shopping = false;
        }
    }
    std::cout << "You leave the shop.\n";
}

bool fightEnemy(Player& player, int fightNumber, const MetaUpgrades& meta) {
    Enemy enemy = generateEnemy();
    std::cout << "\n=== FIGHT #" << fightNumber << " ===\n";
    std::cout << "An enemy appears! ";
    showEnemyStatus(enemy);
    while (player.hp > 0 && enemy.hp > 0) {
        std::cout << "\n-----------------------------\n";
        showPlayerStatus(player);
        showEnemyStatus(enemy);
        std::cout << "\nYour turn. Actions:\n";
        std::cout << "  a - attack\n";
        std::cout << "  s - swap weapon (costs turn)\n";
        std::cout << "  h - use potion\n";
        std::cout << "  o - sort/search weapons\n";
        std::cout << "  p - sort potions\n";
        std::cout << "  q - quit game\n";
        std::cout << "> ";
        char action;
        std::cin >> action;
        bool enemyAlreadyAttackedThisTurn = false;
        if (action == 'q') {
            std::cout << "You flee from the adventure.\n";
            return false;
        } else if (action == 'a') {
            playerAttack(player, enemy, enemyAlreadyAttackedThisTurn);
        } else if (action == 's') {
            swapWeapon(player);
        } else if (action == 'h') {
            usePotion(player);
        } else if (action == 'o') {
            sortInventory(player);
            enemyAlreadyAttackedThisTurn = true;
        } else if (action == 'p') {
            sortPotions(player);
            enemyAlreadyAttackedThisTurn = true;
        } else {
            std::cout << "Invalid action. You hesitate and waste your turn.\n";
        }
        if (player.hp <= 0 || enemy.hp <= 0) break;
        if (!enemyAlreadyAttackedThisTurn) {
            enemyAttack(player, enemy);
        }
    }
    if (player.hp <= 0) {
        std::cout << "\nYou have fallen in battle...\n";
        return false;
    }
    if (enemy.hp <= 0) {
        handleLoot(player, enemy, meta);
        return true;
    }
    return true;
}

bool fightBoss(Player& player, int bossNumber, const MetaUpgrades& meta) {
    Boss boss = generateBoss();
    std::cout << "\n=== BOSS FIGHT #" << bossNumber << " ===\n";
    std::cout << "A boss appears! ";
    showEnemyStatus(boss.enemy);
    bool weaponLocked = false;
    switch (boss.ability) {
        case BossAbility::DropWeapon:
            std::cout << "Boss ability: Disarm! You drop your current weapon.\n";
            if (!player.weapons.empty()) {
                player.weapons.erase(player.weapons.begin() + player.equippedIndex);
                if (player.weapons.empty()) {
                    std::cout << "You have no weapons left! You fight with your fists.\n";
                    player.weapons.push_back({"Fists", WeaponCategory::Melee, 1, 999});
                    player.equippedIndex = 0;
                } else {
                    if (player.equippedIndex >= (int)player.weapons.size()) {
                        player.equippedIndex = 0;
                    }
                }
            }
            break;
        case BossAbility::StealPotions: {
            std::cout << "Boss ability: Potion Drain! It steals all your potions and uses them to empower itself.\n";
            int totalHeal = 0;
            for (const auto& p : player.potions) {
                totalHeal += p.healAmount;
            }
            player.potions.clear();
            if (totalHeal > 0) {
                boss.enemy.maxHp += totalHeal;
                boss.enemy.hp += totalHeal;
                std::cout << "Boss gains " << totalHeal << " extra HP from your potions!\n";
            } else {
                std::cout << "But you had no potions.\n";
            }
            break;
        }
        case BossAbility::LockWeapon:
            std::cout << "Boss ability: Weapon Lock! You cannot change weapons in this fight.\n";
            weaponLocked = true;
            break;
    }
    while (player.hp > 0 && boss.enemy.hp > 0) {
        std::cout << "\n-----------------------------\n";
        showPlayerStatus(player);
        showEnemyStatus(boss.enemy);
        std::cout << "\nYour turn. Actions:\n";
        std::cout << "  a - attack\n";
        if (!weaponLocked) std::cout << "  s - swap weapon (costs turn)\n";
        else std::cout << "  s - (weapon locked, cannot swap)\n";
        std::cout << "  h - use potion\n";
        std::cout << "  o - sort/search weapons\n";
        std::cout << "  p - sort potions\n";
        std::cout << "  q - quit game\n";
        std::cout << "> ";
        char action;
        std::cin >> action;
        bool enemyAlreadyAttackedThisTurn = false;
        if (action == 'q') {
            std::cout << "You flee from the adventure.\n";
            return false;
        } else if (action == 'a') {
            playerAttack(player, boss.enemy, enemyAlreadyAttackedThisTurn);
        } else if (action == 's') {
            if (weaponLocked) {
                std::cout << "Your weapons are locked! You cannot swap this fight.\n";
            } else {
                swapWeapon(player);
            }
        } else if (action == 'h') {
            usePotion(player);
        } else if (action == 'o') {
            sortInventory(player);
            enemyAlreadyAttackedThisTurn = true;
        } else if (action == 'p') {
            sortPotions(player);
            enemyAlreadyAttackedThisTurn = true;
        } else {
            std::cout << "Invalid action. You hesitate and waste your turn.\n";
        }
        if (player.hp <= 0 || boss.enemy.hp <= 0) break;
        if (!enemyAlreadyAttackedThisTurn) {
            enemyAttack(player, boss.enemy);
        }
    }
    if (player.hp <= 0) {
        std::cout << "\nYou have been slain by the boss...\n";
        return false;
    }
    if (boss.enemy.hp <= 0) {
        std::cout << "You defeated the boss! Huge loot!\n";
        currentStep = nullptr;
        handleLoot(player, boss.enemy, meta);
        return true;
    }
    return true;
}

Player createPlayer(const MetaUpgrades& meta) {
    Player p;
    p.maxHp = 10 + meta.extraMaxHp;
    p.hp = p.maxHp;
    p.coins = 0;
    Weapon w1 = generateRandomWeapon(true);
    Weapon w2 = generateRandomWeapon(true);
    p.weapons.push_back(w1);
    p.weapons.push_back(w2);
    p.equippedIndex = 0;
    std::cout << "You start this run with two weapons:\n";
    std::cout << "  [0] ";
    printWeapon(w1);
    std::cout << "\n  [1] ";
    printWeapon(w2);
    std::cout << "\nEquipped: [0]\n";
    return p;
}

void spendSkillPoints(double& skillPoints, MetaUpgrades& meta) {
    int wholePoints = static_cast<int>(skillPoints);
    if (wholePoints <= 0) {
        std::cout << "You have no whole skill points to spend. (" << skillPoints << ")\n";
        return;
    }
    std::cout << "\n=== SKILL TREE UPGRADES ===\n";
    bool upgrading = true;
    while (upgrading && wholePoints > 0) {
        std::cout << "You have " << skillPoints << " total skill points (~" << wholePoints << " whole).\n";
        std::cout << "Choose an upgrade (1 point each):\n";
        std::cout << "  1 - Enchant weapons (+2 dmg to all generated weapons)";
        if (meta.enchantWeapons) std::cout << " [ALREADY UNLOCKED]";
        std::cout << "\n";
        std::cout << "  2 - +1 max HP permanently (for future runs)\n";
        std::cout << "  3 - +10% chance to skip normal encounters (current: "
                  << meta.skipEncounterChance << "%)\n";
        std::cout << "  4 - +1 max weapon slot (current: " << meta.maxWeaponSlots << ")\n";
        std::cout << "  0 - Finish upgrading\n> ";
        int choice;
        std::cin >> choice;
        if (choice == 0) {
            upgrading = false;
            break;
        }
        if (wholePoints <= 0) {
            std::cout << "No more points.\n";
            break;
        }
        switch (choice) {
            case 1:
                if (meta.enchantWeapons) {
                    std::cout << "You already have weapon enchantment. Choose something else.\n";
                } else {
                    meta.enchantWeapons = true;
                    wholePoints--;
                    skillPoints -= 1.0;
                    std::cout << "Your future weapons will have bonus damage!\n";
                }
                break;
            case 2:
                meta.extraMaxHp += 1;
                wholePoints--;
                skillPoints -= 1.0;
                std::cout << "Permanent +1 max HP acquired.\n";
                break;
            case 3:
                if (meta.skipEncounterChance >= 90) {
                    std::cout << "Skip chance already very high.\n";
                } else {
                    meta.skipEncounterChance += 10;
                    if (meta.skipEncounterChance > 90) meta.skipEncounterChance = 90;
                    wholePoints--;
                    skillPoints -= 1.0;
                    std::cout << "Your chance to skip encounters increased to "
                              << meta.skipEncounterChance << "%.\n";
                }
                break;
            case 4:
                if (meta.maxWeaponSlots >= 6) {
                    std::cout << "Max weapon slots already high.\n";
                } else {
                    meta.maxWeaponSlots += 1;
                    wholePoints--;
                    skillPoints -= 1.0;
                    std::cout << "Max weapon slots increased to " << meta.maxWeaponSlots << ".\n";
                }
                break;
            default:
                std::cout << "Invalid choice.\n";
                break;
        }
    }
}

void giveEliteLoot(Player& player, const MetaUpgrades& meta) {
    Weapon w = generateRandomWeapon(false);
    if (w.damage < 0) w.damage = 0;
    int bonus = randomInt(1, 5);
    w.damage += bonus;
    if (w.durability < 10) w.durability = randomInt(10, 20);
    std::cout << "Elite encounter reward: enchanted weapon ";
    printWeapon(w);
    std::cout << "\n";
    addWeaponToInventory(player, w, meta);
    if (currentStep) currentStep->specialType = "Elite Battle";
}

void giveLegendaryLoot(Player& player, const MetaUpgrades& meta) {
    std::vector<std::string> names = {"Excalibur", "Stormbringer", "Dragon Bow", "Void Spear"};
    int idx = randomInt(0, (int)names.size() - 1);
    Weapon w;
    w.name = names[idx];
    w.category = randomChancePercent(50) ? WeaponCategory::Melee : WeaponCategory::Ranged;
    w.damage = randomInt(999, 1200);
    w.durability = 1;
    std::cout << "You open a legendary loot box and find: ";
    printWeapon(w);
    std::cout << "\n";
    addWeaponToInventory(player, w, meta);
    if (currentStep) currentStep->specialType = "Legendary Loot";
}

bool specialEncounter(Player& player, int fightNumber, const MetaUpgrades& meta) {
    int roll = randomInt(1, 100);
    if (currentStep) currentStep->choseSpecial = true;
    if (roll <= 50) {
        std::cout << "\nYou choose a special encounter: Elite battle!\n";
        if (currentStep) currentStep->specialType = "Elite Battle";
        bool survived = fightEnemy(player, fightNumber, meta);
        if (!survived) return false;
        if (player.hp > 0) {
            giveEliteLoot(player, meta);
        }
        return true;
    } else if (roll <= 90) {
        std::cout << "\nYou find a hidden hospital and recover 3 HP.\n";
        player.hp += 3;
        if (player.hp > player.maxHp) player.hp = player.maxHp;
        if (currentStep) {
            currentStep->specialType = "Hospital";
            currentStep->loot.push_back("Healed 3 HP");
        }
        return true;
    } else {
        std::cout << "\nYou discover a legendary loot box!\n";
        giveLegendaryLoot(player, meta);
        return true;
    }
}

void printEncounterMapSummary() {
    if (encounterMap.empty()) return;
    std::cout << "\n=== PATH MAP THIS STAGE ===\n";
    for (const auto& step : encounterMap) {
        std::cout << "Room " << step.number << ":\n";
        if (step.specialOffered) {
            std::cout << "  |-- Normal Path";
            if (!step.choseSpecial) std::cout << " (chosen)";
            std::cout << "\n";
            std::cout << "  |-- Special Path: " << step.specialType;
            if (step.choseSpecial) std::cout << " (chosen)";
            std::cout << "\n";
        } else {
            std::cout << "  Normal Fight (chosen)\n";
        }
        if (!step.loot.empty()) {
            std::cout << "  Loot in this room: ";
            for (size_t i = 0; i < step.loot.size(); ++i) {
                if (i) std::cout << ", ";
                std::cout << step.loot[i];
            }
            std::cout << "\n";
        }
    }
}

int main() {
    std::cout << "=== TURN-BASED COMBAT + SHOP + BOSSES + SKILLS ===\n\n";
    buildSkillTree();
    std::cout << "Skill tree structure:\n";
    printSkillTree(skillRoot);
    setupWorld();
    printWorldPath();

    MetaUpgrades meta;
    double skillPoints = 0.0;
    bool globalPlaying = true;

    while (globalPlaying) {
        setupWeaponDatabase(meta);
        Player player = createPlayer(meta);
        encounterMap.clear();
        int fightNumber = 1;
        int bossNumber = 1;
        int roomsSinceBoss = 0;
        bool runPlaying = true;

        while (runPlaying && player.hp > 0) {
            bool isSpecialOffered = randomChancePercent(30);
            MapStep step;
            step.number = (int)encounterMap.size() + 1;
            step.specialOffered = isSpecialOffered;
            step.choseSpecial = false;
            step.specialType = "Normal";
            step.loot.clear();
            encounterMap.push_back(step);
            currentStep = &encounterMap.back();

            if (isSpecialOffered) {
                std::cout << "\nA special path appears for this room. Choose path:\n";
                std::cout << "  n - normal fight\n";
                std::cout << "  s - special encounter\n";
                std::cout << "> ";
                char choice;
                std::cin >> choice;
                if (choice == 's') {
                    bool ok = specialEncounter(player, fightNumber, meta);
                    fightNumber++;
                    if (!ok) {
                        if (player.hp <= 0) {
                        } else {
                            globalPlaying = false;
                        }
                        runPlaying = false;
                        break;
                    }
                    if (player.hp <= 0) {
                        runPlaying = false;
                        break;
                    }
                } else {
                    if (meta.skipEncounterChance > 0 && randomChancePercent(meta.skipEncounterChance)) {
                        std::cout << "Your skip-encounter skill activates! You avoid a normal fight.\n";
                        fightNumber++;
                    } else {
                        bool survived = fightEnemy(player, fightNumber, meta);
                        fightNumber++;
                        if (!survived) {
                            if (player.hp <= 0) {
                            } else {
                                globalPlaying = false;
                            }
                            runPlaying = false;
                            break;
                        }
                        if (player.hp <= 0) {
                            runPlaying = false;
                            break;
                        }
                    }
                }
            } else {
                if (meta.skipEncounterChance > 0 && randomChancePercent(meta.skipEncounterChance)) {
                    std::cout << "Your skip-encounter skill activates! You avoid a normal fight.\n";
                    fightNumber++;
                } else {
                    bool survived = fightEnemy(player, fightNumber, meta);
                    fightNumber++;
                    if (!survived) {
                        if (player.hp <= 0) {
                        } else {
                            globalPlaying = false;
                        }
                        runPlaying = false;
                        break;
                    }
                    if (player.hp <= 0) {
                        runPlaying = false;
                        break;
                    }
                }
            }

            roomsSinceBoss++;
            if (!runPlaying || player.hp <= 0 || !globalPlaying) break;

            if (roomsSinceBoss >= 3) {
                printEncounterMapSummary();
                encounterMap.clear();
                currentStep = nullptr;
                roomsSinceBoss = 0;

                openShop(player, meta);
                if (player.hp <= 0 || !globalPlaying) {
                    runPlaying = false;
                    break;
                }
                bool bossSurvived = fightBoss(player, bossNumber, meta);
                if (!bossSurvived) {
                    if (player.hp <= 0) {
                    } else {
                        globalPlaying = false;
                    }
                    runPlaying = false;
                    break;
                }
                bossNumber++;
            }

            if (!runPlaying || player.hp <= 0 || !globalPlaying) break;
        }

        printEncounterMapSummary();
        encounterMap.clear();
        currentStep = nullptr;

        if (player.hp <= 0) {
            std::cout << "\n=== YOU DIED THIS RUN ===\n";
            std::cout << "You had " << player.coins << " unspent coins.\n";
            double gained = player.coins * 0.1;
            skillPoints += gained;
            std::cout << "They convert into " << gained << " skill points.\n";
            player.coins = 0;
            spendSkillPoints(skillPoints, meta);
        }

        globalPlaying = false;
    }

    std::cout << "\n=== GAME OVER ===\n";
    std::cout << "Thanks for playing!\n";
    return 0;
}
