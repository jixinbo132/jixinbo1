#ifndef __FONT_H
#define __FONT_H

/* 本文件由 tools/gen_font.py 自动生成, 请勿手动修改 */

#ifdef __cplusplus
extern "C" {
#endif

/* 16x16 汉字点阵, 每行2字节, 共32字节/字 */
extern const unsigned char hz_16x16[];
/* 8x16 ASCII 点阵, 0x20~0x7E, 16字节/字 */
extern const unsigned char ascii_8x16[];
/* 16x32 大数字点阵, 对应字串 "0123456789.-C% " */
extern const unsigned char big_16x32[];

/* 汉字索引宏 */
#define HZ_WEN           0  /* 温 */
#define HZ_SHI           1  /* 湿 */
#define HZ_DU            2  /* 度 */
#define HZ_SHI_SHI       3  /* 实 */
#define HZ_SHI_JIAN      4  /* 时 */
#define HZ_JIAN          5  /* 监 */
#define HZ_CE            6  /* 测 */
#define HZ_DANG          7  /* 当 */
#define HZ_QIAN          8  /* 前 */
#define HZ_SHU           9  /* 数 */
#define HZ_JU            10  /* 据 */
#define HZ_TONG          11  /* 统 */
#define HZ_JI            12  /* 计 */
#define HZ_ZUI           13  /* 最 */
#define HZ_GAO           14  /* 高 */
#define HZ_DI            15  /* 低 */
#define HZ_CAI           16  /* 采 */
#define HZ_YANG          17  /* 样 */
#define HZ_CI            18  /* 次 */
#define HZ_YUN           19  /* 运 */
#define HZ_XING          20  /* 行 */
#define HZ_JIAN_G        21  /* 间 */
#define HZ_ZHENG         22  /* 正 */
#define HZ_CHANG         23  /* 常 */
#define HZ_YI            24  /* 异 */
#define HZ_AN            25  /* 按 */
#define HZ_JIAN_KEY      26  /* 键 */
#define HZ_QIE           27  /* 切 */
#define HZ_HUAN          28  /* 换 */
#define HZ_FEN           29  /* 分 */
#define HZ_PING          30  /* 屏 */
#define HZ_PING_AVG      31  /* 平 */
#define HZ_JUN           32  /* 均 */
#define HZ_LI            33  /* 历 */
#define HZ_SHI_HIS       34  /* 史 */
#define HZ_CHUAN         35  /* 传 */
#define HZ_GAN           36  /* 感 */
#define HZ_QI            37  /* 器 */
#define HZ_GU            38  /* 故 */
#define HZ_ZHANG         39  /* 障 */
#define HZ_TI            40  /* 提 */
#define HZ_SHI_TIP       41  /* 示 */
#define HZ_QING          42  /* 请 */
#define HZ_DENG          43  /* 等 */
#define HZ_DAI           44  /* 待 */
#define HZ_READ          45  /* 读 */
#define HZ_QU            46  /* 取 */
#define HZ_CHENG         47  /* 成 */
#define HZ_GONG          48  /* 功 */
#define HZ_SHI_FAIL      49  /* 失 */
#define HZ_BAI           50  /* 败 */
#define HZ_ZHI           51  /* 值 */
#define HZ_ZHUANG        52  /* 状 */
#define HZ_TAI           53  /* 态 */
#define HZ_MIAN          54  /* 面 */
#define HZ_BAO           55  /* 报 */
#define HZ_JING          56  /* 警 */
#define HZ_SHANG         57  /* 上 */
#define HZ_XIA           58  /* 下 */
#define HZ_FAN           59  /* 返 */
#define HZ_HUI           60  /* 回 */
#define HZ_MIAO          61  /* 秒 */
#define HZ_LEI           62  /* 累 */
#define HZ_DING          63  /* 定 */
#define HZ_ZHOU          64  /* 周 */
#define HZ_QI_PERIOD     65  /* 期 */

#define HZ_JI_NAME       66  /* 季 */
#define HZ_XIN           67  /* 新 */
#define HZ_BO            68  /* 博 */

/* 大字索引: 用 BIG_IDX(c) 取大字在 big_16x32 中的序号 */
#define BIG_IDX(c)  ((c)>='0'&&(c)<='9') ? ((c)-'0') : \
                 ((c)=='.')?10 : ((c)=='-')?11 : ((c)=='C')?12 : \
                 ((c)=='%')?13 : 14

#ifdef __cplusplus
}
#endif

#endif
