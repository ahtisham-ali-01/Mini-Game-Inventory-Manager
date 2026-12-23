"""Writes synthetic weapons: ID|Name|Category|Damage|Price|Level|Qty"""
import sys
names = "IronSword ShadowBlade FireAxe IceDagger WarHammer LongBow StormSpear SilverMace MagicWand DragonShield CrystalSword DarkScythe RuneAxe PhoenixSpear TitanHammer VenomBlade".split()
cats = "Sword Axe Bow Dagger Spear Staff Shield Armor Potion".split()
n = int(sys.argv[1]) if len(sys.argv) > 1 else 100000
with open("weapons.txt", "w") as f:
    for i in range(1, n + 1):
        f.write(f"{100000+i}|{names[(i-1)%16]}{i}|{cats[(i-1)%9]}|{10+i*17%191}|{50+i*37%4951}|{1+i%60}|{1+i%25}\n")
