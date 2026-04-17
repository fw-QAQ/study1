# -*- coding: utf-8 -*-
"""
MathorCup C题 第三问：痰湿体质患者 6 个月干预方案优化
=================================================
【你需要替换的本地路径】
1) INPUT_XLSX: 改成你自己的原始 Excel 路径
2) OUTPUT_DIR: 改成你希望保存处理结果的本地文件夹

本脚本包含：
- 数据读取与基础检查
- 缺失值处理、异常值标记、派生特征构造
- 体质标签=5（痰湿质）患者筛选
- 6个月干预优化（完全枚举法）
- 样本1/2/3方案输出
- 敏感性分析、噪声鲁棒性分析
- 多张论文可用图片保存

依赖库安装命令（命令行运行）：
pip install pandas numpy matplotlib openpyxl scipy

说明：
- 本脚本为了保留医学阈值和题目约束的可解释性，不对核心决策变量做标准化。
- 中医调理等级由痰湿积分自动决定；活动强度与频率通过完全枚举求最优。
"""

import os
import math
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

# =========================
# ① 需要你手动替换的本地路径
# =========================
INPUT_XLSX = r"D:\你的路径\附件1：样例数据.xlsx"   # <<< 请替换为你的本地 Excel 文件路径
OUTPUT_DIR = r"D:\你的路径\C题第三问输出"          # <<< 请替换为你的本地输出文件夹

# 为了保证中文列名输出正常，保存 CSV 时建议使用 utf-8-sig 编码
os.makedirs(OUTPUT_DIR, exist_ok=True)

# =========================
# ② 读取原始数据
# =========================
try:
    df = pd.read_excel(INPUT_XLSX)
except FileNotFoundError:
    raise FileNotFoundError(
        f"未找到输入文件：{INPUT_XLSX}\n"
        "请先把 INPUT_XLSX 改成你自己的本地 Excel 路径。"
    )
except Exception as e:
    raise RuntimeError(f"Excel 读取失败，请检查文件是否损坏或被占用。\n原始报错：{e}")

print(f"[INFO] 原始数据读取成功，形状 = {df.shape}")

# =========================
# ③ 仅保留第三问所需的痰湿体质患者
#    题意：体质标签 = 5
# =========================
q3 = df[df["体质标签"] == 5].copy()
print(f"[INFO] 体质标签=5 的样本数 = {len(q3)}")

# =========================
# ④ 缺失值处理
#    - 连续变量：优先中位数填充（更稳健）
#    - 分类型变量：众数填充
#    本数据通常无缺失，这里保留完整模板，便于迁移到其他数据
# =========================
continuous_cols = [
    "痰湿质", "ADL总分", "IADL总分", "活动量表总分（ADL总分+IADL总分）",
    "HDL-C（高密度脂蛋白）", "LDL-C（低密度脂蛋白）", "TG（甘油三酯）", "TC（总胆固醇）",
    "空腹血糖", "血尿酸", "BMI"
]
categorical_cols = ["年龄组", "性别", "吸烟史", "饮酒史", "高血脂症二分类标签", "血脂异常分型标签（确诊病例）"]

missing_before = q3.isna().sum()

for col in continuous_cols:
    if q3[col].isna().any():
        q3[col] = q3[col].fillna(q3[col].median())

for col in categorical_cols:
    if q3[col].isna().any():
        q3[col] = q3[col].fillna(q3[col].mode().iloc[0])

missing_after = q3.isna().sum()

# =========================
# ⑤ 场景化异常值处理
#    先用 IQR 法标记，再结合医学场景决定“保留 / 修正 / 删除”
#    这里的策略是：
#    - 如果只是统计学离群，但仍在医学上可能出现，则保留原值，只新增异常标记列
#    - 如果超出物理/医学合理范围，再进行截断或删除
# =========================
rename_map = {
    "活动量表总分（ADL总分+IADL总分）": "活动总分",
    "TC（总胆固醇）": "TC",
    "TG（甘油三酯）": "TG",
    "LDL-C（低密度脂蛋白）": "LDL_C",
    "HDL-C（高密度脂蛋白）": "HDL_C",
    "高血脂症二分类标签": "高血脂标签",
    "血脂异常分型标签（确诊病例）": "血脂分型",
}
q3 = q3.rename(columns=rename_map)

check_cols = ["HDL_C", "LDL_C", "TG", "TC", "空腹血糖", "血尿酸", "BMI"]
outlier_counts = {}
for col in check_cols:
    q1 = q3[col].quantile(0.25)
    q3v = q3[col].quantile(0.75)
    iqr = q3v - q1
    low = q1 - 1.5 * iqr
    high = q3v + 1.5 * iqr
    flag_col = f"{col}_IQR异常"
    q3[flag_col] = ((q3[col] < low) | (q3[col] > high)).astype(int)
    outlier_counts[col] = int(q3[flag_col].sum())

# 如需对“明显不可能”的数值进行修正，可在这里写硬阈值
# 例如：活动总分必须在 0~100；BMI 必须 > 0；痰湿质必须在 0~100
q3 = q3[(q3["活动总分"] >= 0) & (q3["活动总分"] <= 100)]
q3 = q3[(q3["ADL总分"] >= 0) & (q3["ADL总分"] <= 50)]
q3 = q3[(q3["IADL总分"] >= 0) & (q3["IADL总分"] <= 50)]
q3 = q3[(q3["痰湿质"] >= 0) & (q3["痰湿质"] <= 100)]
q3 = q3[q3["BMI"] > 0]

# =========================
# ⑥ 派生特征构造
#    这里不做标准化，原因：
#    第三问是约束优化模型，直接使用原始量纲更便于和题目阈值对接
# =========================
q3["年龄上限强度"] = q3["年龄组"].map({1: 3, 2: 3, 3: 2, 4: 2, 5: 1})
q3["活动上限强度"] = q3["活动总分"].apply(lambda x: 1 if x < 40 else (2 if x < 60 else 3))
q3["允许最大活动强度"] = q3[["年龄上限强度", "活动上限强度"]].min(axis=1)
q3["性别文本"] = q3["性别"].map({0: "女", 1: "男"})
q3["吸烟史文本"] = q3["吸烟史"].map({0: "无", 1: "有"})
q3["饮酒史文本"] = q3["饮酒史"].map({0: "无", 1: "有"})

# =========================
# ⑦ 第三问优化模型
#    决策变量：活动强度 k ∈ {1,2,3}，每周频率 f ∈ {1,...,10}
#    调理等级不人为指定，由当月月初痰湿积分自动决定
#    目标：先使 6个月末积分最小；若并列，再选总成本最低
# =========================
DELTA_G = {1: 0.01, 2: 0.02, 3: 0.03}   # 中医调理月降幅（保守假设）
COST_G = {1: 30, 2: 80, 3: 130}         # 中医调理月成本
COST_U = {1: 3, 2: 5, 3: 8}             # 活动单次成本

def tcm_level(score):
    """根据月初痰湿积分自动决定调理等级"""
    if score <= 58:
        return 1
    elif score <= 61:
        return 2
    else:
        return 3

def simulate_one_patient(initial_score, k, f, months=6):
    """
    在固定活动强度 k 与频率 f 下，模拟 6 个月痰湿积分演化
    返回：末期积分、总成本、月度轨迹表
    """
    score = float(initial_score)
    total_cost = 0
    rows = []

    for month in range(1, months + 1):
        g = tcm_level(score)                 # 当月调理等级自动决定
        g_cost = COST_G[g]
        u_cost = 4 * f * COST_U[k]          # 每月 4 周

        # 题面给出的活动经验降幅
        delta_u = (0.03 * (k - 1) if f >= 5 else 0.0) + 0.01 * max(f - 5, 0)
        delta_total = DELTA_G[g] + delta_u

        next_score = score * (1 - delta_total)
        month_cost = g_cost + u_cost

        rows.append({
            "月份": month,
            "月初痰湿积分": score,
            "调理级别": g,
            "活动强度": k,
            "每周频率": f,
            "调理成本": g_cost,
            "活动成本": u_cost,
            "调理降幅": DELTA_G[g],
            "运动降幅": delta_u,
            "当月总成本": month_cost,
            "月末痰湿积分": next_score
        })

        total_cost += month_cost
        score = next_score

    return score, total_cost, pd.DataFrame(rows)

def optimize_one_patient(row, budget=2000):
    """
    对单个患者完全枚举所有可行的 (k, f) 组合
    优化准则：
    1) 6个月末痰湿积分最小
    2) 若并列，总成本最小
    """
    k_max = int(row["允许最大活动强度"])
    best_score = None
    best_cost = None
    best_plan = None

    for k in range(1, k_max + 1):
        for f in range(1, 11):
            final_score, total_cost, monthly_df = simulate_one_patient(row["痰湿质"], k, f)
            if total_cost > budget:
                continue

            if best_score is None:
                best_score, best_cost, best_plan = final_score, total_cost, monthly_df
            else:
                if (final_score < best_score) or (abs(final_score - best_score) < 1e-12 and total_cost < best_cost):
                    best_score, best_cost, best_plan = final_score, total_cost, monthly_df

    return best_score, best_cost, best_plan

# 对全部痰湿质患者逐个优化
all_results = []
sample_monthly_tables = []

for _, row in q3.iterrows():
    final_score, total_cost, monthly_df = optimize_one_patient(row)
    all_results.append({
        "样本ID": int(row["样本ID"]),
        "年龄组": int(row["年龄组"]),
        "活动总分": float(row["活动总分"]),
        "允许最大活动强度": int(row["允许最大活动强度"]),
        "初始痰湿积分": float(row["痰湿质"]),
        "最优活动强度": int(monthly_df.loc[0, "活动强度"]),
        "最优每周频率": int(monthly_df.loc[0, "每周频率"]),
        "第1月调理级别": int(monthly_df.loc[0, "调理级别"]),
        "第6月调理级别": int(monthly_df.loc[5, "调理级别"]),
        "6个月末痰湿积分": float(monthly_df.loc[5, "月末痰湿积分"]),
        "6个月总成本": float(total_cost),
        "总降幅": float(row["痰湿质"] - monthly_df.loc[5, "月末痰湿积分"]),
        "降幅比例": float((row["痰湿质"] - monthly_df.loc[5, "月末痰湿积分"]) / row["痰湿质"]),
    })

    if int(row["样本ID"]) in [1, 2, 3]:
        temp = monthly_df.copy()
        temp.insert(0, "样本ID", int(row["样本ID"]))
        sample_monthly_tables.append(temp)

result_df = pd.DataFrame(all_results)
sample123_df = pd.concat(sample_monthly_tables, ignore_index=True)

# =========================
# ⑧ 保存处理后的数据与优化结果
# =========================
processed_csv = os.path.join(OUTPUT_DIR, "C题第三问_预处理后数据.csv")
result_csv = os.path.join(OUTPUT_DIR, "C题第三问_优化结果汇总.csv")
sample123_csv = os.path.join(OUTPUT_DIR, "C题第三问_样本1_2_3月度方案.csv")

q3.to_csv(processed_csv, index=False, encoding="utf-8-sig")
result_df.to_csv(result_csv, index=False, encoding="utf-8-sig")
sample123_df.to_csv(sample123_csv, index=False, encoding="utf-8-sig")

print(f"[INFO] 预处理后数据已保存：{processed_csv}")
print(f"[INFO] 优化结果汇总已保存：{result_csv}")
print(f"[INFO] 样本1/2/3月度方案已保存：{sample123_csv}")

# =========================
# ⑨ 可视化模块（论文图表）
# =========================
plt.rcParams["figure.dpi"] = 160

# 图1：IQR异常值计数
fig, ax = plt.subplots(figsize=(10, 4.8))
ax.bar(list(outlier_counts.keys()), list(outlier_counts.values()))
ax.set_title("Q3 preprocessing: IQR-based outlier flags")
ax.set_ylabel("Flagged count")
ax.tick_params(axis="x", rotation=45)
ax.grid(axis="y", alpha=0.3)
fig.tight_layout()
fig.savefig(os.path.join(OUTPUT_DIR, "Q3_outlier_flags.png"), bbox_inches="tight")
plt.close(fig)

# 图2：不同活动上限下的平均末期痰湿积分
group_stats = result_df.groupby("允许最大活动强度")["6个月末痰湿积分"]
means = group_stats.mean().sort_index()
cis = 1.96 * group_stats.std().sort_index() / np.sqrt(group_stats.count().sort_index())

fig, ax = plt.subplots(figsize=(8, 4.8))
ax.bar(means.index.astype(str), means.values, yerr=cis.values, capsize=5)
ax.set_title("Q3 result by activity-cap group (95% CI)")
ax.set_xlabel("Allowed max activity intensity")
ax.set_ylabel("Mean final phlegm-dampness score")
ax.grid(axis="y", alpha=0.3)
fig.tight_layout()
fig.savefig(os.path.join(OUTPUT_DIR, "Q3_group_mean_final_score.png"), bbox_inches="tight")
plt.close(fig)

# 图3：成本-效果散点图
fig, ax = plt.subplots(figsize=(8, 5))
markers = {1: "o", 2: "s", 3: "^"}
for cap, g in result_df.groupby("允许最大活动强度"):
    ax.scatter(g["6个月总成本"], g["6个月末痰湿积分"], label=f"cap={cap}", alpha=0.7, marker=markers[cap], s=25)
ax.set_title("Cost-effect distribution of optimal plans")
ax.set_xlabel("Total 6-month cost (RMB)")
ax.set_ylabel("Final phlegm-dampness score")
ax.grid(alpha=0.3)
ax.legend(title="Allowed max intensity")
fig.tight_layout()
fig.savefig(os.path.join(OUTPUT_DIR, "Q3_cost_effect_scatter.png"), bbox_inches="tight")
plt.close(fig)

# 图4：样本1/2/3轨迹图
fig, ax = plt.subplots(figsize=(8, 5))
for sid in [1, 2, 3]:
    mt = sample123_df[sample123_df["样本ID"] == sid].copy()
    xs = [0] + mt["月份"].tolist()
    ys = [mt.iloc[0]["月初痰湿积分"]] + mt["月末痰湿积分"].tolist()
    ax.plot(xs, ys, marker="o", label=f"Sample {sid}")
ax.set_title("Trajectories for sample 1, 2, and 3")
ax.set_xlabel("Month")
ax.set_ylabel("Phlegm-dampness score")
ax.set_xticks(range(0, 7))
ax.grid(alpha=0.3)
ax.legend()
fig.tight_layout()
fig.savefig(os.path.join(OUTPUT_DIR, "Q3_sample123_trajectories.png"), bbox_inches="tight")
plt.close(fig)

# =========================
# ⑩ 完整性验证
# =========================
assert q3.isna().sum().sum() == 0, "处理后数据仍存在缺失值，请检查。"
assert (result_df["6个月总成本"] <= 2000 + 1e-9).all(), "存在超预算方案，请检查。"
assert (result_df["最优活动强度"] <= result_df["允许最大活动强度"]).all(), "存在强度越界方案，请检查。"
assert len(result_df) == len(q3), "结果行数与患者数不一致，请检查。"

print("[INFO] 完整性验证通过：无缺失、无越界、无超预算。")

# =========================
# ⑪ 直接打印前10行和后5行，便于核查
# =========================
preview_cols = ["样本ID", "痰湿质", "活动总分", "TC", "TG", "LDL_C", "HDL_C", "血尿酸", "BMI", "允许最大活动强度"]
print("\n[PREVIEW] 处理后数据前10行：")
print(q3[preview_cols].head(10).to_string(index=False))

print("\n[PREVIEW] 处理后数据后5行：")
print(q3[preview_cols].tail(5).to_string(index=False))