#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "i18n.h"

/* The Chinese catalogue. The English strings are the keys; the table is only
 * consulted while LANGUAGE_ZH is selected. Keep the placeholders (%d, %s, ...)
 * in the same order as the English text because i18n_printf formats with the
 * translated string. i18n_printf translates the format, so plain string
 * arguments (names, event prose, ...) go through i18n_text() at the call site. */

typedef struct
{
    const char *english;
    const char *chinese;
} Translation;

static const Translation TRANSLATIONS[] = {
    /* Player-facing UI messages */
    {"\n%s%s appears! (HP %d)\n", "\n%s%s出现了！（生命 %d）\n"},
    {"Elite ", "精英 "},
    {"It intends to: %s\n", "意图：%s\n"},
    {"Monster log: you have met this one before.\n", "怪物图鉴：你之前见过它。\n"},
    {"\nThe enemy dropped a %s.\n", "\n敌人掉落了 %s。\n"},
    {"\nThe room is clear.\n", "\n房间肃清了。\n"},
    {", ", "，"},
    {"%s%d dmg", "%s%d 伤害"},
    {" (%d if set up)", "（满足条件时 %d）"},
    {"%s%d dmg to all", "%s%d 伤害（全体）"},
    {"%s%d dmg, +%d per use", "%s%d 伤害，每次使用 +%d"},
    {"%s%d per %s", "%s%d 伤害（每层 %s）"},
    {"%s%d per %s (consumes)", "%s%d 伤害（每层 %s，消耗）"},
    {"%sdamage = shield", "%s伤害 = 护盾"},
    {"%sdamage = missing health", "%s伤害 = 已损生命"},
    {"%srepeat last skill", "%s重复上一个技能"},
    {"%sshield %d", "%s护盾 %d"},
    {"%sshield = damage dealt", "%s护盾 = 造成的伤害"},
    {"%sshield = missing health", "%s护盾 = 已损生命"},
    {"%s+%d marks if debuffed", "%s+%d 标记（目标带其它负面时）"},
    {"%sspend a mark: next use doubles", "%s消耗 1 层标记：下一次翻倍"},
    {"%sspend %d %s", "%s消耗 %d %s"},
    {"%sarms counter", "%s架起反击"},
    {"%sguess the next intent: +2 marks", "%s猜下一个意图：猜中 +2 标记"},
    {"%shalve damage if vulnerable", "%s目标有易伤时，本回合受伤减半"},
    {"%sskips target's action", "%s跳过目标的行动"},
    {"%s+1 vulnerable each turn", "%s每回合 +1 易伤"},
    {"%sblock the next hit", "%s挡下下一次受击"},
    {"%s%d thorns this turn", "%s本回合荆棘 %d"},
    {"%sshield persists", "%s护盾保留"},
    {"%sforce a defend", "%s强制目标防御"},
    {"%sseal their ability", "%s封印目标的能力"},
    {"%s+%d dmg next skill", "%s下一个技能 +%d 伤害"},
    {"%sdouble the next skill", "%s下一个技能翻倍"},
    {" (pierce)", "（穿刺）"},
    {"no effect", "无效果"},
    {"  defeated\n", "  已击败\n"},
    {"  HP %d/%d  shield %d  vuln %d  marks %d  weak %d  intent %s\n", "  生命 %d/%d  护盾 %d  易伤 %d  标记 %d  虚弱 %d  意图 %s\n"},
    {"You   HP %d/%d  shield %d%s%s%s%s%s\n", "你  生命 %d/%d  护盾 %d%s%s%s%s%s\n"},
    {"  (guarded)", "  （戒备）"},
    {"  (warded)", "  （结界）"},
    {"  (loaded)", "  （蓄力）"},
    {"  (thorns)", "  （荆棘）"},
    {"  (overcharged)", "  （超载）"},
    {"      debuffs: ", "      负面状态："},
    {"none", "无"},
    {"nothing", "无"},
    {"  %d. %-15s [%c]  ", "  %d. %s [%c]  "},
    {"  %d. %-24s", "  %d. %s"},
    {"%c %d. %-14s", "%c %d. %s"},
    {"  (locked)", "  （已锁定）"},
    {"  %d. Potions (%d)\n", "  %d. 药水 (%d)\n"},
    {"  0. Change target\n", "  0. 切换目标\n"},
    {"Choose a target:\n", "选择目标：\n"},
    {"  %d. %s (HP %d)\n", "  %d. %s（生命 %d）\n"},
    {"  0. Back\n", "  0. 返回\n"},
    {"Potions - a free action, and you may drink as many as you like:\n", "药水——免费动作，想喝多少瓶都可以：\n"},
    {"  (empty)\n", "  （空）\n"},
    {"You use the %s.\n", "你使用了 %s。\n"},
    {"That potion has no target.\n", "这瓶药水没有可用目标。\n"},
    {"Enter a number.\n", "请输入数字。\n"},
    {"That skill is locked this turn.\n", "这个技能本回合被锁定了。\n"},
    {"You do not have what this skill needs.\n", "你不满足这个技能的条件。\n"},
    {"You deal %d damage%s.\n", "你造成了 %d 点伤害%s。\n"},
    {" (pierces shield)", "（无视护盾）"},
    {"Counter bonus: +%d.\n", "反击加成：+%d。\n"},
    {"You gain %d shield.\n", "你获得 %d 点护盾。\n"},
    {"You nullify %s.\n", "你无效化了 %s。\n"},
    {"Nothing happens.\n", "什么也没有发生。\n"},
    {"Guess %s's next intent: 1 attack, 2 defend, 3 special\n", "猜 %s 的下一个意图：1 攻击，2 防御，3 特殊\n"},
    {"%s carries %d mark%s.\n", "%s 身上有 %d 层标记%s。\n"},
    {"s", ""},
    {"Unknown action.\n", "未知操作。\n"},
    {"You still have an extra action this turn.\n", "你本回合还有一次额外行动。\n"},
    {"%s is nullified and does nothing.\n", "%s 被无效化，无法行动。\n"},
    {"%s attacks, but the marks swallow the blow.\n", "%s 发起攻击，但标记挡下了这一击。\n"},
    {"%s attacks for %d.\n", "%s 造成 %d 点伤害。\n"},
    {"%s gains %d shield.\n", "%s 获得 %d 点护盾。\n"},
    {"%s defends.\n", "%s 选择防御。\n"},
    {"%s curses you.\n", "%s 诅咒了你。\n"},
    {"%s becomes intangible.\n", "%s 进入虚化。\n"},
    {"%s locks %d of your skills.\n", "%s 锁定了你的 %d 个技能。\n"},
    {"%s grows stronger.\n", "%s 变得更强了。\n"},
    {"%s regenerates %d.\n", "%s 回复了 %d 点生命。\n"},
    {"%s splits into two!\n", "%s 分裂成两个了！\n"},
    {"You are afflicted: %s.\n", "你被施加了：%s。\n"},
    {"Cold Read was right: %s gains 2 marks.\n", "冷读猜中了：%s 获得 2 层标记。\n"},
    {"No route left.\n", "无路可走。\n"},
    {"\nNext node (floor %d):\n", "\n下一站（第 %d 层）：\n"},
    {"  %d. column %c - %s\n", "  %d. %c 列 - %s\n"},
    {"Pick 1-%d.\n", "请输入 1-%d。\n"},
    {"There is nothing new to learn.\n", "没有新技能可学。\n"},
    {"Choose a skill (0 to skip):\n", "选择一个技能（0 跳过）：\n"},
    {"You pass on the offer.\n", "你放弃了这次提议。\n"},
    {"You recover %d health.\n", "你回复了 %d 点生命。\n"},
    {"You lose %d health.\n", "你失去了 %d 点生命。\n"},
    {"Your maximum health rises by %d.\n", "你的最大生命提高了 %d。\n"},
    {"Your maximum health falls by %d.\n", "你的最大生命降低了 %d。\n"},
    {"You gain a %s.\n", "你获得了 %s。\n"},
    {"EVENT: %s\n", "事件：%s\n"},
    {"  0. Leave\n", "  0. 离开\n"},
    {"You move on.\n", "你继续前进。\n"},
    {"Continue? 1 yes, 0 no\n", "继续？1 是，0 否\n"},
    {"You find a quiet corner to rest.\n", "你找到一处安静的角落休息。\n"},
    {"  1. Recover 20%% of your health\n", "  1. 回复 20%% 的生命\n"},
    {"  2. Raise your max health by 5 and heal 5\n", "  2. 最大生命 +5，并回复 5 点生命\n"},
    {"You feel tougher.\n", "你感觉更强壮了。\n"},
    {"You recover.\n", "你回复了生命。\n"},
    {"\nReplace which slot? (0 to cancel)\n", "\n替换哪一个技能位？（0 取消）\n"},
    {"Kept the current loadout.\n", "保留当前技能配置。\n"},
    {"Replaced %s with %s.\n", "将 %s 替换为 %s。\n"},
    {"\nNo new skills available.\n", "\n没有可用的新技能。\n"},
    {"Learn a skill (0 to skip):\n", "学习一个技能（0 跳过）：\n"},
    {"Skipped.\n", "已跳过。\n"},
    {"MONSTER LOG", "怪物图鉴"},
    {"  %-14s  (met)\n", "  %s（已遇见）\n"},
    {"  %-14s  ???\n", "  %s  ???\n"},
    {"\nDiscovered %d/%d.\n", "\n已发现 %d/%d。\n"},
    {"0. Back\n", "0. 返回\n"},
    {"THE VAULT", "宝库"},
    {"1. New run\n", "1. 开始新一局\n"},
    {"2. Monster log (%d/%d)\n", "2. 怪物图鉴 (%d/%d)\n"},
    {"3. Quit\n", "3. 退出\n"},
    {"4. Language / 语言\n", "4. 语言 / Language\n"},
    {"\nVault seed: %u\n", "\n宝库种子：%u\n"},
    {"Unknown option.\n", "未知选项。\n"},
    {"You fall in the vault.\n", "你倒在了宝库中。\n"},
    {"Battles won %d, monsters %d/%d.\n", "已赢下 %d 场战斗，图鉴 %d/%d。\n"},
    {"The Warden falls. You clear the vault.\n", "守望者倒下了。你清空了宝库。\n"},
    {"\nPress Enter to continue...", "\n按回车继续..."},

    /* Skills */
    {"Strike", "打击"},
    {"Guard", "防御"},
    {"Rising Strike", "升势打击"},
    {"Counter Stance", "反击架势"},
    {"Pierce", "穿刺"},
    {"Nullify", "无效化"},
    {"Opening Cut", "破绽一击"},
    {"Exploit", "乘虚而入"},
    {"Finisher", "终结"},
    {"Braced Guard", "蓄势防御"},
    {"Wound Stance", "乘伤架势"},
    {"Siphon Strike", "汲取打击"},
    {"Expose", "暴露"},
    {"Mark Target", "标记目标"},
    {"Loaded Strike", "蓄力打击"},
    {"Detonate", "引爆"},
    {"Cold Read", "冷读"},
    {"Seize Opening", "抓住破绽"},
    {"Mark Ward", "标记护盾"},
    {"Whirlwind", "旋风斩"},
    {"Contagion", "传染"},
    {"Chain Mark", "连锁标记"},
    {"Crushing Sweep", "碾压横扫"},
    {"Dread Roar", "恐惧咆哮"},
    {"Shield Bash", "盾击"},
    {"Thorns Stance", "荆棘架势"},
    {"Bulwark", "壁垒"},
    {"Crushing Weight", "重压"},
    {"Weakening Blow", "削弱打击"},
    {"Disarm", "缴械"},
    {"Misdirect", "误导"},
    {"Brand", "烙印"},
    {"Seal", "封印"},
    {"Overcharge", "超载"},
    {"Echo", "回声"},
    {"Momentum", "势头"},
    {"Blood Blade", "鲜血之刃"},
    {"Blood Ward", "鲜血护盾"},

    /* Monsters */
    {"Gaunt Rat", "瘦鼠"},
    {"Cave Bat", "洞蝠"},
    {"Rot Wisp", "腐灵"},
    {"Stone Crawler", "石爬者"},
    {"Slime", "史莱姆"},
    {"Goblin Scrapper", "哥布林打手"},
    {"Cursed Acolyte", "咒术侍僧"},
    {"Mud Golem", "泥傀儡"},
    {"Sword Wraith", "剑魂"},
    {"Plague Hound", "疫犬"},
    {"Iron Sentinel", "铁哨兵"},
    {"Rift Stalker", "裂隙潜行者"},
    {"Bone Collector", "收骨者"},
    {"Frost Warden", "霜卫"},
    {"Jailer", "枷锁看守"},
    {"Chained Convict", "锁链囚徒"},
    {"Greater Slime", "大史莱姆"},
    {"Holy Statue", "神圣石像"},
    {"Armored Warrior", "披甲战士"},
    {"Grudge Ghost", "怨念幽灵"},
    {"Vault Warden", "宝库守望者"},

    /* Potions */
    {"Shield Potion", "护盾药水"},
    {"Damage Potion", "伤害药水"},
    {"Vulnerable Potion", "易伤药水"},
    {"Weak Potion", "虚弱药水"},
    {"Mark Potion", "标记药水"},
    {"Cleanse Potion", "净化药水"},
    {"Thorn Potion", "荆棘药水"},
    {"Focus Potion", "专注药水"},
    {"Healing Potion", "治疗药水"},
    {"Smoke Potion", "烟雾药水"},
    {"Extra Action Potion", "疾行药水"},
    {"Doubling Potion", "倍增药水"},
    {"Refresh Potion", "重振药水"},
    {"Rare Shield Potion", "稀有护盾药水"},
    {"Rare Damage Potion", "稀有伤害药水"},
    {"Rare Vulnerable Potion", "稀有易伤药水"},
    {"Rare Weak Potion", "稀有虚弱药水"},
    {"Rare Mark Potion", "稀有标记药水"},
    {"Rare Cleanse Potion", "稀有净化药水"},
    {"Rare Thorn Potion", "稀有荆棘药水"},
    {"Rare Focus Potion", "稀有专注药水"},
    {"Rare Healing Potion", "稀有治疗药水"},
    {"Rare Smoke Potion", "稀有烟雾药水"},
    {"Rare Extra Action Potion", "稀有疾行药水"},
    {"Rare Doubling Potion", "稀有倍增药水"},
    {"Rare Refresh Potion", "稀有重振药水"},

    /* Status, intent, room and kind names */
    {"weak", "虚弱"},
    {"vulnerable", "易伤"},
    {"gnaw", "啃咬"},
    {"bleed", "流血"},
    {"frostbite", "霜冻"},
    {"haunt", "缠魂"},
    {"screech", "尖啸"},
    {"adhesion", "黏附"},
    {"mire", "泥泞"},
    {"retribution", "反噬"},
    {"bone spur", "骨刺"},
    {"sunder", "破甲"},
    {"plague", "疫病"},
    {"lock", "锁定"},
    {"mark", "标记"},
    {"attack", "攻击"},
    {"defend", "防御"},
    {"special", "特殊"},
    {"unknown", "未知"},
    {"defense", "防御"},
    {"ability", "能力"},
    {"battle", "战斗"},
    {"elite", "精英"},
    {"rest", "休息"},
    {"event", "事件"},
    {"boss", "首领"},

    /* Events: Sealed Scroll */
    {"Sealed Scroll", "密封卷轴"},
    {"A sealed scroll rests on a stone pedestal. The wax is still warm, and the runes cut into the parchment seem to drink the torchlight. A voice in your head whispers that it only asks for a little blood.", "一卷密封的卷轴静静躺在石台上。封蜡还带着余温，刻在羊皮纸上的符文仿佛在吸吮火光。一个声音在你脑海中低语：它只需要一点鲜血。"},
    {"Leave it alone", "离开，不去碰它"},
    {"You step away from the pedestal. The whispering fades, and the scroll waits for the next traveler.", "你从石台前退开。低语渐渐消散，卷轴等待着下一位旅人。"},
    {"Pay 8 max HP for Blood Blade", "支付 8 点最大生命，换取鲜血之刃"},
    {"You press your palm to the scroll. Eight years of life drain into the ink, and a crimson blade takes shape in your hand. You learned Blood Blade.", "你把掌心按在卷轴上。八年的寿命流入墨迹，一柄猩红之刃在你手中成形。你学会了鲜血之刃。"},
    {"Pay 8 max HP for Blood Ward", "支付 8 点最大生命，换取鲜血护盾"},
    {"You press your palm to the scroll. Eight years of life drain into the ink, and a shield of hardened blood closes around your arm. You learned Blood Ward.", "你把掌心按在卷轴上。八年的寿命流入墨迹，一面由凝固鲜血铸成的盾牌环住你的手臂。你学会了鲜血护盾。"},

    /* Events: Peddler */
    {"Peddler", "行商"},
    {"A peddler with too many teeth waves you over to a cart full of odds and ends. 'You look half dead,' he says. 'I can fix that, or I can make you stronger. Everything has a price.'", "一个长着太多牙齿的货郎朝你招手，示意你过去看他那辆堆满杂货的推车。“你看起来半死不活，”他说，“我能治好你，也能让你更强。什么东西都有个价钱。”"},
    {"Leave", "离开"},
    {"You wave the peddler away and keep walking. He calls after you, but you do not look back.", "你挥手打发走货郎，继续赶路。他在你身后喊了几句，但你头也没回。"},
    {"Rest and recover", "休息并恢复"},
    {"The peddler shares a thin soup and lets you sit by his fire. You recover 8 HP.", "货郎分给你一碗稀薄的汤，让你坐在火边歇息。你回复了 8 点生命。"},
    {"Pay 6 HP for a skill", "支付 6 点生命，换取一个技能"},
    {"The peddler cuts your arm and reads the blood, then grins and offers you a choice of techniques. You lose 6 HP and pick one skill.", "货郎划开你的手臂端详血液，随后咧嘴一笑，让你从几种技艺中挑一种。你失去了 6 点生命，并选择一个技能。"},

    /* Events: Old Dice */
    {"Old Dice", "旧骰子"},
    {"A pair of bone dice sits on a rotting table. A faded sign reads: 'Roll for fortune. No refunds.' There is nobody around to stop you.", "一副骨质骰子摆在腐朽的桌上。褪色的招牌写着：“掷骰求运，概不退换。”周围没有别人会阻止你。"},
    {"You leave the dice where they lie. Fortune is not worth the trouble today.", "你让骰子留在原处。今天的运气不值得惹这个麻烦。"},
    {"Roll the dice", "掷骰子"},
    {"The dice come up double sixes. A rare potion materializes in your pack.", "骰子掷出两个六。一瓶稀有的药水出现在你的背包里。"},
    {"The dice come up a modest pair. A normal potion appears in your pack.", "骰子掷出很普通的一对。一瓶普通药水出现在你的背包里。"},
    {"The dice come up snake eyes. A spectral blade slashes your side for 6 damage.", "骰子掷出两个一。一道幽灵般的刀光划过你的身体，造成 6 点伤害。"},

    /* Events: Blood Altar */
    {"Blood Altar", "血祭坛"},
    {"A stone altar with a rusted basin waits in the middle of the chamber. The basin is empty, but the runes around it glow faintly. A plaque reads: 'Give blood, and the altar may give more back.'", "一座石祭坛立在房间中央，上面嵌着一只生锈的盆。盆是空的，但周围的符文微微发光。铭牌上写着：“献上鲜血，祭坛或会回报更多。”"},
    {"You leave the altar untouched. The runes dim behind you.", "你离开祭坛，没有碰它。符文在你身后黯淡下去。"},
    {"Offer 10 HP", "献上 10 点生命"},
    {"Your blood fills the basin. The runes flare, and new vigor surges through you. Max HP +10.", "你的血液注满石盆。符文骤然亮起，新的活力涌遍全身。最大生命 +10。"},
    {"Your blood fills the basin, and nothing answers. You staunch the wound and walk away 10 HP lighter.", "你的血液注满石盆，却没有任何回应。你按住伤口走开，失去了 10 点生命。"},

    /* Events: Abandoned Camp */
    {"Abandoned Camp", "废弃营地"},
    {"A cold campfire and a torn tent mark an abandoned camp. The coals are still faintly warm, and no one has claimed the place. It might be safe to rest here.", "一摊冰冷的营火和一顶破帐篷标出了一处废弃营地。余烬尚有余温，也没人占据这里。在这里休息也许是安全的。"},
    {"You leave the camp behind and press on into the dark.", "你把营地抛在身后，继续走入黑暗。"},
    {"Rest", "休息"},
    {"You rest by the embers and recover 14 HP.", "你在余烬旁歇息，回复了 14 点生命。"},
    {"You close your eyes, and wake to something growling at the edge of the firelight. Battle!", "你合上眼睛，醒来时听见有东西在火光边缘低吼。战斗！"},

    /* Events: Mimic Chest */
    {"Mimic Chest", "宝箱"},
    {"A heavy chest sits in the middle of the room, its lid cracked open just enough to show a glint of gold. The wood looks strangely... toothy.", "房间正中放着一只沉重的宝箱，箱盖裂开一条缝，刚好露出一点金光。木头看起来……莫名地像长着牙齿。"},
    {"You leave the chest alone. Whatever is inside can keep it.", "你别开那只箱子。里面的东西留给自己吧。"},
    {"Open it", "打开它"},
    {"The chest is full of potions. You take two rare potions.", "箱子里装满了药水。你拿走了两瓶稀有药水。"},
    {"The chest is mostly junk, but one normal potion is still good.", "箱子里大多是垃圾，不过还有一瓶普通药水完好可用。"},
    {"The lid snaps shut on your arm - a mimic! You tear yourself free and lose 15 HP.", "箱盖猛地合上咬住你的手臂——是宝箱怪！你挣脱出来，失去 15 点生命。"},

    /* Events: Gambler's Coin */
    {"Gambler's Coin", "赌徒硬币"},
    {"A gaunt gambler flips a tarnished coin and catches it without looking. 'Heads or tails?' he asks. 'Winner walks away healthier.' He does not explain what the loser gets.", "一个骨瘦如柴的赌徒抛起一枚失去光泽的硬币，看也不看就接住。“正面还是反面？”他问，“赢的人能更健康地离开。”他没说输的人会得到什么。"},
    {"You decline the game. The gambler shrugs and flips the coin for himself.", "你拒绝了赌局。赌徒耸耸肩，自顾自抛起了硬币。"},
    {"Call heads", "猜正面"},
    {"The coin lands heads. The gambler pays up without a word. Max HP +8.", "硬币落在正面。赌徒二话不说付了账。最大生命 +8。"},
    {"The coin lands tails. The gambler grins and takes his fee in blood. You lose 8 HP.", "硬币落在反面。赌徒咧嘴一笑，用鲜血收走了他的赌资。你失去了 8 点生命。"},
    {"Call tails", "猜反面"},
    {"The coin lands tails. The gambler pays up without a word. Max HP +8.", "硬币落在反面。赌徒二话不说付了账。最大生命 +8。"},
    {"The coin lands heads. The gambler grins and takes his fee in blood. You lose 8 HP.", "硬币落在正面。赌徒咧嘴一笑，用鲜血收走了他的赌资。你失去了 8 点生命。"},

    /* Events: Ancient Library */
    {"Ancient Library", "古图书馆"},
    {"Rows of ruined shelves stretch into the dark. Most of the books have rotted away, but a single tome lies open on a lectern, its pages still crisp. The air tastes of dust and old ink.", "一排排残破的书架延伸进黑暗。大部分书都已腐烂，只有一册巨著摊在讲经台上，书页依然完好。空气里弥漫着陈年灰尘与旧墨的气味。"},
    {"You leave the tome to the dust and walk on.", "你把巨著留给灰尘，继续向前。"},
    {"Study", "研读"},
    {"You pore over the tome for hours. When you close it, you have learned a technique. Choose a skill.", "你埋头研读巨著好几个小时。合上书时，你学会了一门技艺。请选择一个技能。"},
    {"A ward carved into the pages bites into your hand. You lose 8 HP.", "书页上刻着的守护符突然咬住你的手。你失去了 8 点生命。"},

};

static Language current_language = LANGUAGE_EN;

void i18n_set_language(Language language)
{
    current_language = language;
}

Language i18n_language(void)
{
    return current_language;
}

const char *i18n_text(const char *english)
{
    size_t i;

    if (english == NULL || current_language != LANGUAGE_ZH)
    {
        return english;
    }

    for (i = 0; i < sizeof TRANSLATIONS / sizeof TRANSLATIONS[0]; i++)
    {
        if (strcmp(TRANSLATIONS[i].english, english) == 0)
        {
            return TRANSLATIONS[i].chinese;
        }
    }

    /* A missing translation falls back to the canonical English text. */
    return english;
}

int i18n_printf(const char *format, ...)
{
    va_list args;
    int written;

    va_start(args, format);
    written = vprintf(i18n_text(format), args);
    va_end(args);

    return written;
}
