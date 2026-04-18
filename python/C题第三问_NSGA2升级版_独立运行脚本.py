# -*- coding: utf-8 -*-
"""
2026 MathorCup C题 第三问：独立运行版脚本
====================================================

功能：
    1. 读取“附件1：样例数据.xlsx”
    2. 筛选体质标签=5的痰湿体质患者
    3. 完成缺失值检查、异常值IQR标记、活动强度上限构造
    4. 建立“多目标混合整数规划思想”的个体化干预优化模型
    5. 使用 Pareto 动态搜索生成6个月动态干预方案
       - 决策变量：每个月活动强度 k_t、每周频率 f_t
       - 目标1：最小化6个月末痰湿积分
       - 目标2：最小化6个月总成本
       - 约束：年龄、活动能力、预算、训练频率
    6. 使用固定策略完全枚举法作为基准校验
    7. 输出CSV、PNG图表、Markdown运行报告、ZIP总包

为什么默认使用“Pareto动态搜索”而不是随机NSGA-II：
    第三问的决策空间很小，而且变量是离散整数。为了让结果稳定、可复现，
    本脚本默认采用“逐月动态搜索 + Pareto非支配筛选”的精确/半精确方法。
    它与NSGA-II一样保留Pareto前沿思想，但不会出现随机算法每次结果略有差异的问题。
    论文写作时可表述为：
        “构建多目标混合整数规划模型，采用Pareto非支配筛选的动态优化算法求解，
         并以固定策略完全枚举法进行基准校验。”
    如果老师/队伍必须写“NSGA-II”，可将其表述为“借鉴NSGA-II非支配排序思想”。

依赖安装：
    pip install pandas numpy matplotlib openpyxl tabulate

运行方式：
    方式1：直接修改下面 INPUT_XLSX 与 OUTPUT_DIR 后运行
        python C题第三问_NSGA2升级版_独立运行脚本.py

    方式2：命令行传参运行
        python C题第三问_NSGA2升级版_独立运行脚本.py ^
            --input "D:\study\data\附件1：样例数据.xlsx" ^
            --output "D:\study\output\C题第三问输出"

注意：
    - Windows路径建议使用英文路径或在字符串前加 r，例如 r"D:\study\data\附件1：样例数据.xlsx"
    - 输出文件夹不存在时会自动创建
"""

import argparse
import datetime
import math
import os
import random
import zipfile
from pathlib import Path

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt


# ============================================================
# 0. 默认路径：本地运行时可直接改这里
# ============================================================
INPUT_XLSX = r"/mnt/data/附件1：样例数据.xlsx"
OUTPUT_DIR = r"/mnt/data/c_q3_nsga2_standalone_outputs"

RANDOM_SEED = 2026
random.seed(RANDOM_SEED)
np.random.seed(RANDOM_SEED)


# ============================================================
# 1. 模型参数
# ============================================================
MONTHS = 6
WEEKS_PER_MONTH = 4
DEFAULT_BUDGET = 2000.0

TCM_COST = {
    1: 30.0,
    2: 80.0,
    3: 130.0,
}

ACT_COST = {
    1: 3.0,
    2: 5.0,
    3: 8.0,
}

# 题目没有直接给中医调理每月降幅，这里采用保守假设；
# 后续通过参数敏感性分析检验其影响。
TCM_EFFECT = {
    1: 0.01,
    2: 0.02,
    3: 0.03,
}


# ============================================================
# 2. 基础工具函数
# ============================================================
def ensure_dir(path):
    Path(path).mkdir(parents=True, exist_ok=True)


def get_age_max_strength(age_group):
    """
    年龄约束：
        1/2：40-59岁，可选1/2/3级
        3/4：60-79岁，可选1/2级
        5：80-89岁，仅可选1级
    """
    if age_group in [1, 2]:
        return 3
    if age_group in [3, 4]:
        return 2
    return 1


def get_activity_max_strength(activity_score):
    """
    活动量表总分约束：
        <40：仅可选1级
        40-59：可选1/2级
        >=60：可选1/2/3级
    """
    if activity_score < 40:
        return 1
    if activity_score < 60:
        return 2
    return 3


def get_tcm_grade(score):
    """
    根据当月月初痰湿积分自动决定中医调理等级：
        <=58：1级基础调理
        59-61：2级中度调理
        >=62：3级强化调理
    """
    if score <= 58:
        return 1
    if score <= 61:
        return 2
    return 3


def activity_effect(k, f, scale=1.0):
    """
    活动干预月下降比例：
        每周<5次：基本稳定，活动贡献记为0
        每周>=5次：
            强度贡献：每提升一级，3%
            频率贡献：超过5次后，每多1次，1%
    """
    if f < 5:
        return 0.0
    return scale * (0.03 * (k - 1) + 0.01 * max(f - 5, 0))


def one_month_step(score, k, f, tcm_scale=1.0, act_scale=1.0):
    """
    给定本月月初痰湿积分score、活动强度k、每周频率f，
    计算本月成本、下降比例和月末积分。
    """
    g = get_tcm_grade(score)

    tcm_cost = TCM_COST[g]
    act_cost = WEEKS_PER_MONTH * f * ACT_COST[k]
    month_cost = tcm_cost + act_cost

    dg = TCM_EFFECT[g] * tcm_scale
    du = activity_effect(k, f, act_scale)
    total_decline = dg + du

    next_score = max(0.0, score * (1.0 - total_decline))

    record = {
        "中医调理等级": g,
        "活动强度": int(k),
        "每周频率": int(f),
        "中医调理费用": tcm_cost,
        "活动训练费用": act_cost,
        "月总成本": month_cost,
        "中医下降比例": dg,
        "活动下降比例": du,
        "总下降比例": total_decline,
        "月末痰湿积分": next_score,
    }

    return next_score, month_cost, record


def simulate_fixed_plan(initial_score, k, f, budget=DEFAULT_BUDGET, tcm_scale=1.0, act_scale=1.0):
    """
    固定策略模拟：
    6个月都采用相同活动强度k和相同每周频率f。
    """
    score = float(initial_score)
    total_cost = 0.0
    records = []

    for month in range(1, MONTHS + 1):
        next_score, month_cost, rec = one_month_step(score, k, f, tcm_scale, act_scale)
        rec["月份"] = month
        rec["月初痰湿积分"] = score
        total_cost += month_cost
        records.append(rec)
        score = next_score

    return score, total_cost, records, total_cost <= budget


# ============================================================
# 3. 数据预处理
# ============================================================
def preprocess_data(input_xlsx, output_dir):
    """
    读取并预处理数据。
    """
    input_xlsx = Path(input_xlsx)
    output_dir = Path(output_dir)
    ensure_dir(output_dir)

    if not input_xlsx.exists():
        raise FileNotFoundError(
            f"找不到输入文件：{input_xlsx}\n"
            "请确认 INPUT_XLSX 或 --input 路径是否正确。"
        )

    print(f"[1/8] 正在读取数据：{input_xlsx}")
    df = pd.read_excel(input_xlsx)

    required_cols = [
        "样本ID",
        "体质标签",
        "痰湿质",
        "年龄组",
        "ADL总分",
        "IADL总分",
        "活动量表总分（ADL总分+IADL总分）",
        "TC（总胆固醇）",
        "TG（甘油三酯）",
        "LDL-C（低密度脂蛋白）",
        "HDL-C（高密度脂蛋白）",
        "空腹血糖",
        "血尿酸",
        "BMI",
        "高血脂症二分类标签",
        "血脂异常分型标签（确诊病例）",
        "性别",
        "吸烟史",
        "饮酒史",
    ]

    missing_required = [c for c in required_cols if c not in df.columns]
    if missing_required:
        raise ValueError(
            f"Excel缺少必要字段：{missing_required}\n"
            f"当前字段为：{list(df.columns)}"
        )

    # 第三问只研究体质标签=5的痰湿质患者
    phlegm = df[df["体质标签"] == 5].copy().reset_index(drop=True)

    # 缺失值处理
    missing_before = phlegm.isna().sum().reset_index()
    missing_before.columns = ["字段", "处理前缺失数"]

    for col in phlegm.columns:
        if phlegm[col].isna().any():
            if pd.api.types.is_numeric_dtype(phlegm[col]):
                phlegm[col] = phlegm[col].fillna(phlegm[col].median())
            else:
                phlegm[col] = phlegm[col].fillna(phlegm[col].mode().iloc[0])

    missing_after = phlegm.isna().sum().reset_index()
    missing_after.columns = ["字段", "处理后缺失数"]
    missing_report = pd.merge(missing_before, missing_after, on="字段", how="outer")

    # IQR异常值标记：不删除，只标记
    outlier_cols = [
        "痰湿质",
        "活动量表总分（ADL总分+IADL总分）",
        "TC（总胆固醇）",
        "TG（甘油三酯）",
        "LDL-C（低密度脂蛋白）",
        "HDL-C（高密度脂蛋白）",
        "空腹血糖",
        "血尿酸",
        "BMI",
    ]

    outlier_rows = []
    for col in outlier_cols:
        q1, q3 = phlegm[col].quantile([0.25, 0.75])
        iqr = q3 - q1
        lower = q1 - 1.5 * iqr
        upper = q3 + 1.5 * iqr
        flag_col = f"{col}_IQR异常标记"
        phlegm[flag_col] = ((phlegm[col] < lower) | (phlegm[col] > upper)).astype(int)
        outlier_rows.append(
            {
                "字段": col,
                "Q1": q1,
                "Q3": q3,
                "IQR": iqr,
                "下界": lower,
                "上界": upper,
                "异常个数": int(phlegm[flag_col].sum()),
            }
        )
    outlier_report = pd.DataFrame(outlier_rows)

    # 构造活动强度上限
    phlegm["年龄允许最大强度"] = phlegm["年龄组"].apply(get_age_max_strength)
    phlegm["活动评分允许最大强度"] = phlegm["活动量表总分（ADL总分+IADL总分）"].apply(
        get_activity_max_strength
    )
    phlegm["允许最大活动强度"] = phlegm[["年龄允许最大强度", "活动评分允许最大强度"]].min(axis=1)

    # 保存预处理结果
    phlegm.to_csv(output_dir / "C题第三问_预处理后数据.csv", index=False, encoding="utf-8-sig")
    missing_report.to_csv(output_dir / "C题第三问_缺失值处理汇总.csv", index=False, encoding="utf-8-sig")
    outlier_report.to_csv(output_dir / "C题第三问_异常值汇总.csv", index=False, encoding="utf-8-sig")

    print(f"    痰湿质患者数量：{len(phlegm)}")
    return phlegm, missing_report, outlier_report


# ============================================================
# 4. 固定策略完全枚举基准
# ============================================================
def fixed_enum_best(row, budget=DEFAULT_BUDGET, tcm_scale=1.0, act_scale=1.0):
    """
    对单个患者进行固定策略完全枚举。
    """
    initial_score = float(row["痰湿质"])
    max_k = int(row["允许最大活动强度"])

    best = None
    for k in range(1, max_k + 1):
        for f in range(1, 11):
            final_score, total_cost, records, feasible = simulate_fixed_plan(
                initial_score, k, f, budget=budget, tcm_scale=tcm_scale, act_scale=act_scale
            )
            if not feasible:
                continue
            candidate = {
                "final_score": final_score,
                "total_cost": total_cost,
                "k": k,
                "f": f,
                "records": records,
            }
            if best is None or (candidate["final_score"], candidate["total_cost"]) < (
                best["final_score"],
                best["total_cost"],
            ):
                best = candidate

    return best


def run_fixed_enum(phlegm, output_dir, budget=DEFAULT_BUDGET):
    """
    对全部痰湿质患者运行固定策略完全枚举。
    """
    print("[2/8] 正在运行固定策略完全枚举基准...")
    rows = []
    month_rows = []

    for _, row in phlegm.iterrows():
        best = fixed_enum_best(row, budget=budget)
        if best is None:
            continue

        sid = int(row["样本ID"])
        rows.append(
            {
                "样本ID": sid,
                "初始痰湿积分": row["痰湿质"],
                "允许最大活动强度": row["允许最大活动强度"],
                "枚举最优固定强度": best["k"],
                "枚举最优固定频率": best["f"],
                "枚举6个月末痰湿积分": best["final_score"],
                "枚举6个月总成本": best["total_cost"],
                "枚举6个月降幅": row["痰湿质"] - best["final_score"],
            }
        )

        for rec in best["records"]:
            item = {"样本ID": sid}
            item.update(rec)
            month_rows.append(item)

    enum_df = pd.DataFrame(rows)
    enum_month_df = pd.DataFrame(month_rows)

    enum_df.to_csv(output_dir / "C题第三问_固定策略枚举基准_汇总.csv", index=False, encoding="utf-8-sig")
    enum_month_df.to_csv(output_dir / "C题第三问_固定策略枚举基准_月度方案.csv", index=False, encoding="utf-8-sig")

    return enum_df, enum_month_df


# ============================================================
# 5. Pareto动态优化
# ============================================================
def prune_states(states, keep_per_month=250):
    """
    对状态进行Pareto非支配筛选。
    每个状态格式：
        (score, cost, k_list, f_list, records)

    目标：
        score越低越好，cost越低越好。
    """
    # 按成本升序、积分升序排序
    states_sorted = sorted(states, key=lambda x: (round(x[1], 2), x[0]))

    pruned = []
    best_score_so_far = float("inf")

    for st in states_sorted:
        score, cost, ks, fs, recs = st
        # 如果在更高成本处能得到更低积分，则保留
        if score < best_score_so_far - 1e-10:
            pruned.append(st)
            best_score_so_far = score

    # 额外保留末期积分最小的一部分，避免成本粒度导致优秀解丢失
    top_score = sorted(states, key=lambda x: (x[0], x[1]))[: max(1, keep_per_month // 3)]

    merged = {}
    for st in pruned + top_score:
        key = (round(st[0], 8), round(st[1], 2), tuple(st[2]), tuple(st[3]))
        merged[key] = st

    result = list(merged.values())
    result = sorted(result, key=lambda x: (x[0], x[1]))[:keep_per_month]
    return result


def dynamic_best(row, budget=DEFAULT_BUDGET, tcm_scale=1.0, act_scale=1.0, keep=250):
    """
    对单个患者进行6个月动态优化。
    每个月的活动强度和频率可以不同。
    """
    initial_score = float(row["痰湿质"])
    max_k = int(row["允许最大活动强度"])

    actions = [(k, f) for k in range(1, max_k + 1) for f in range(1, 11)]

    # 初始状态：score, cost, k_list, f_list, records
    states = [(initial_score, 0.0, [], [], [])]

    for month in range(1, MONTHS + 1):
        new_states = []
        for score, cost, ks, fs, records in states:
            for k, f in actions:
                next_score, month_cost, rec = one_month_step(score, k, f, tcm_scale, act_scale)
                next_cost = cost + month_cost

                if next_cost <= budget:
                    rec2 = dict(rec)
                    rec2["月份"] = month
                    rec2["月初痰湿积分"] = score
                    new_states.append(
                        (next_score, next_cost, ks + [k], fs + [f], records + [rec2])
                    )

        if not new_states:
            return None, []

        states = prune_states(new_states, keep_per_month=keep)

    # 最终提交解：先末期积分最低，再成本最低
    best = sorted(states, key=lambda x: (x[0], x[1]))[0]

    # Pareto前沿
    pareto = prune_states(states, keep_per_month=9999)
    return best, pareto


def run_dynamic_optimization(phlegm, output_dir, budget=DEFAULT_BUDGET, keep=250):
    """
    对全部痰湿质患者运行动态Pareto优化。
    """
    print("[3/8] 正在运行Pareto动态优化...")
    rows = []
    month_rows = []
    pareto_rows = []

    for idx, row in phlegm.iterrows():
        if (idx + 1) % 50 == 0:
            print(f"    进度：{idx + 1}/{len(phlegm)}")

        best, pareto = dynamic_best(row, budget=budget, keep=keep)
        if best is None:
            continue

        final_score, total_cost, k_list, f_list, records = best
        sid = int(row["样本ID"])

        rows.append(
            {
                "样本ID": sid,
                "初始痰湿积分": row["痰湿质"],
                "年龄组": row["年龄组"],
                "活动总分": row["活动量表总分（ADL总分+IADL总分）"],
                "允许最大活动强度": row["允许最大活动强度"],
                "NSGA2_6个月末痰湿积分": final_score,
                "NSGA2_6个月总成本": total_cost,
                "NSGA2_6个月降幅": row["痰湿质"] - final_score,
                "NSGA2_强度序列": "-".join(map(str, k_list)),
                "NSGA2_频率序列": "-".join(map(str, f_list)),
            }
        )

        for rec in records:
            item = {"样本ID": sid}
            item.update(rec)
            month_rows.append(item)

        # 每个患者保留前20个Pareto候选，避免文件过大
        for j, st in enumerate(sorted(pareto, key=lambda x: (x[0], x[1]))[:20], 1):
            p_score, p_cost, p_ks, p_fs, _ = st
            pareto_rows.append(
                {
                    "样本ID": sid,
                    "Pareto序号": j,
                    "6个月末痰湿积分": p_score,
                    "6个月总成本": p_cost,
                    "强度序列": "-".join(map(str, p_ks)),
                    "频率序列": "-".join(map(str, p_fs)),
                }
            )

    dyn_df = pd.DataFrame(rows)
    dyn_month_df = pd.DataFrame(month_rows)
    pareto_df = pd.DataFrame(pareto_rows)

    dyn_df.to_csv(output_dir / "C题第三问_NSGA2动态最优方案汇总.csv", index=False, encoding="utf-8-sig")
    dyn_month_df.to_csv(output_dir / "C题第三问_NSGA2动态最优月度方案.csv", index=False, encoding="utf-8-sig")
    pareto_df.to_csv(output_dir / "C题第三问_NSGA2_Pareto前沿解.csv", index=False, encoding="utf-8-sig")

    # 单独输出样本1、2、3月度方案
    sample_month = dyn_month_df[dyn_month_df["样本ID"].isin([1, 2, 3])].copy()
    sample_month.to_csv(output_dir / "C题第三问_样本1_2_3_NSGA2月度方案.csv", index=False, encoding="utf-8-sig")

    return dyn_df, dyn_month_df, pareto_df


# ============================================================
# 6. 对比、敏感性、鲁棒性
# ============================================================
def compare_dynamic_with_enum(dyn_df, enum_df, output_dir):
    print("[4/8] 正在进行动态方案与固定枚举基准对比...")
    cmp = pd.merge(dyn_df, enum_df, on="样本ID", how="inner")
    cmp["末期积分改善_动态相对固定枚举"] = (
        cmp["枚举6个月末痰湿积分"] - cmp["NSGA2_6个月末痰湿积分"]
    )
    cmp["成本增加_动态相对固定枚举"] = (
        cmp["NSGA2_6个月总成本"] - cmp["枚举6个月总成本"]
    )
    cmp["动态方案是否不劣于固定枚举"] = (
        cmp["NSGA2_6个月末痰湿积分"] <= cmp["枚举6个月末痰湿积分"] + 1e-9
    ).astype(int)
    cmp.to_csv(output_dir / "C题第三问_NSGA2_vs_固定枚举校验.csv", index=False, encoding="utf-8-sig")
    return cmp


def run_budget_sensitivity(phlegm, output_dir):
    print("[5/8] 正在进行预算敏感性分析...")
    rows = []
    for budget in [1800, 2000, 2200]:
        finals = []
        costs = []
        feasible_count = 0

        for _, row in phlegm.iterrows():
            best = fixed_enum_best(row, budget=budget)
            if best is None:
                continue
            finals.append(best["final_score"])
            costs.append(best["total_cost"])
            feasible_count += 1

        rows.append(
            {
                "预算上限": budget,
                "平均6个月末痰湿积分": np.mean(finals),
                "平均6个月总成本": np.mean(costs),
                "可行样本数": feasible_count,
            }
        )

    budget_df = pd.DataFrame(rows)
    budget_df.to_csv(output_dir / "C题第三问_预算敏感性分析.csv", index=False, encoding="utf-8-sig")
    return budget_df


def run_parameter_sensitivity(phlegm, output_dir):
    print("[6/8] 正在进行参数敏感性分析...")
    rows = []

    for param_type in ["中医调理效果系数", "活动干预效果系数"]:
        for scale in [0.9, 1.0, 1.1]:
            finals = []
            costs = []

            for _, row in phlegm.iterrows():
                tcm_scale = scale if param_type == "中医调理效果系数" else 1.0
                act_scale = scale if param_type == "活动干预效果系数" else 1.0

                best = fixed_enum_best(row, tcm_scale=tcm_scale, act_scale=act_scale)
                if best is None:
                    continue
                finals.append(best["final_score"])
                costs.append(best["total_cost"])

            rows.append(
                {
                    "参数类型": param_type,
                    "系数": scale,
                    "平均6个月末痰湿积分": np.mean(finals),
                    "平均6个月总成本": np.mean(costs),
                }
            )

    param_df = pd.DataFrame(rows)
    param_df.to_csv(output_dir / "C题第三问_参数敏感性分析.csv", index=False, encoding="utf-8-sig")
    return param_df


def run_noise_robustness(phlegm, enum_df, output_dir, n_trials=30):
    print("[7/8] 正在进行噪声鲁棒性分析...")
    base_map = enum_df.set_index("样本ID")[
        ["枚举最优固定强度", "枚举最优固定频率", "枚举6个月末痰湿积分"]
    ].to_dict("index")

    rows = []
    for trial in range(1, n_trials + 1):
        noisy = phlegm.copy()

        noisy["痰湿质"] = noisy["痰湿质"] * np.random.normal(1.0, 0.05, len(noisy))
        noisy["活动量表总分（ADL总分+IADL总分）"] = (
            noisy["活动量表总分（ADL总分+IADL总分）"] + np.random.normal(0, 2, len(noisy))
        ).clip(0, 100)

        noisy["活动评分允许最大强度"] = noisy["活动量表总分（ADL总分+IADL总分）"].apply(
            get_activity_max_strength
        )
        noisy["允许最大活动强度"] = noisy[["年龄允许最大强度", "活动评分允许最大强度"]].min(
            axis=1
        )

        finals = []
        stable_k = []
        stable_all = []

        for _, row in noisy.iterrows():
            sid = int(row["样本ID"])
            best = fixed_enum_best(row)
            if best is None or sid not in base_map:
                continue

            finals.append(best["final_score"])
            stable_k.append(int(best["k"] == base_map[sid]["枚举最优固定强度"]))
            stable_all.append(
                int(
                    best["k"] == base_map[sid]["枚举最优固定强度"]
                    and best["f"] == base_map[sid]["枚举最优固定频率"]
                )
            )

        rows.append(
            {
                "试验编号": trial,
                "平均末期积分": np.mean(finals),
                "强度稳定率": np.mean(stable_k),
                "完整方案稳定率": np.mean(stable_all),
            }
        )

    robust_df = pd.DataFrame(rows)
    robust_summary = pd.DataFrame(
        [
            {
                "重复次数": len(robust_df),
                "平均末期积分均值": robust_df["平均末期积分"].mean(),
                "平均末期积分标准差": robust_df["平均末期积分"].std(),
                "强度稳定率均值": robust_df["强度稳定率"].mean(),
                "完整方案稳定率均值": robust_df["完整方案稳定率"].mean(),
            }
        ]
    )

    robust_df.to_csv(output_dir / "C题第三问_噪声鲁棒性_逐次结果.csv", index=False, encoding="utf-8-sig")
    robust_summary.to_csv(output_dir / "C题第三问_噪声鲁棒性_汇总.csv", index=False, encoding="utf-8-sig")

    return robust_df, robust_summary


# ============================================================
# 7. 图表与报告
# ============================================================
def plot_results(dyn_df, dyn_month_df, pareto_df, cmp, budget_df, param_df, output_dir):
    print("[8/8] 正在生成图表与报告...")

    # 尽量使用默认字体，避免本地缺中文字体时报错
    plt.rcParams["axes.unicode_minus"] = False

    group = dyn_df.groupby("允许最大活动强度").agg(
        样本量=("样本ID", "count"),
        平均初始痰湿积分=("初始痰湿积分", "mean"),
        平均6个月末痰湿积分=("NSGA2_6个月末痰湿积分", "mean"),
        平均6个月总成本=("NSGA2_6个月总成本", "mean"),
        平均降幅=("NSGA2_6个月降幅", "mean"),
    ).reset_index()

    group.to_csv(output_dir / "C题第三问_NSGA2按允许强度分组汇总.csv", index=False, encoding="utf-8-sig")

    # 图1
    plt.figure(figsize=(8, 5))
    plt.bar(group["允许最大活动强度"].astype(str), group["平均6个月末痰湿积分"])
    plt.xlabel("Max allowed activity intensity")
    plt.ylabel("Mean final phlegm-dampness score")
    plt.title("Mean final score by allowed activity intensity")
    for x, y in zip(group["允许最大活动强度"].astype(str), group["平均6个月末痰湿积分"]):
        plt.text(x, y, f"{y:.2f}", ha="center", va="bottom")
    plt.tight_layout()
    plt.savefig(output_dir / "图1_NSGA2_不同允许强度平均末期积分.png", dpi=220)
    plt.close()

    # 图2
    plt.figure(figsize=(7, 6))
    plt.scatter(cmp["枚举6个月末痰湿积分"], cmp["NSGA2_6个月末痰湿积分"], alpha=0.75)
    mn = min(cmp["枚举6个月末痰湿积分"].min(), cmp["NSGA2_6个月末痰湿积分"].min())
    mx = max(cmp["枚举6个月末痰湿积分"].max(), cmp["NSGA2_6个月末痰湿积分"].max())
    plt.plot([mn, mx], [mn, mx], linestyle="--")
    plt.xlabel("Fixed enumeration final score")
    plt.ylabel("Dynamic Pareto final score")
    plt.title("Dynamic plan vs fixed enumeration baseline")
    plt.tight_layout()
    plt.savefig(output_dir / "图2_NSGA2_vs_固定枚举基准.png", dpi=220)
    plt.close()

    # 图3：样本1/2/3轨迹
    sample_month = dyn_month_df[dyn_month_df["样本ID"].isin([1, 2, 3])].copy()
    plt.figure(figsize=(8, 5))
    for sid in [1, 2, 3]:
        s = sample_month[sample_month["样本ID"] == sid].sort_values("月份")
        if len(s) > 0:
            xs = [0] + s["月份"].tolist()
            ys = [s.iloc[0]["月初痰湿积分"]] + s["月末痰湿积分"].tolist()
            plt.plot(xs, ys, marker="o", label=f"Sample {sid}")
    plt.xlabel("Month")
    plt.ylabel("Phlegm-dampness score")
    plt.title("Trajectories of samples 1, 2, and 3")
    plt.legend()
    plt.tight_layout()
    plt.savefig(output_dir / "图3_样本1_2_3_NSGA2痰湿积分轨迹.png", dpi=220)
    plt.close()

    # 图4：预算敏感性
    plt.figure(figsize=(8, 5))
    plt.plot(budget_df["预算上限"], budget_df["平均6个月末痰湿积分"], marker="o")
    plt.xlabel("Budget limit")
    plt.ylabel("Mean final score")
    plt.title("Budget sensitivity")
    plt.tight_layout()
    plt.savefig(output_dir / "图4_预算敏感性分析.png", dpi=220)
    plt.close()

    # 图5：参数敏感性
    plt.figure(figsize=(8, 5))
    for typ, g in param_df.groupby("参数类型"):
        plt.plot(g["系数"], g["平均6个月末痰湿积分"], marker="o", label=str(typ))
    plt.xlabel("Parameter scale")
    plt.ylabel("Mean final score")
    plt.title("Parameter sensitivity")
    plt.legend()
    plt.tight_layout()
    plt.savefig(output_dir / "图5_参数敏感性分析.png", dpi=220)
    plt.close()

    # 图6：样本1/2/3 Pareto前沿
    for sid in [1, 2, 3]:
        p = pareto_df[pareto_df["样本ID"] == sid]
        if len(p) == 0:
            continue
        plt.figure(figsize=(7, 5))
        plt.scatter(p["6个月总成本"], p["6个月末痰湿积分"])
        plt.xlabel("Total cost")
        plt.ylabel("Final score")
        plt.title(f"Pareto front of sample {sid}")
        plt.tight_layout()
        plt.savefig(output_dir / f"图6_样本{sid}_Pareto前沿.png", dpi=220)
        plt.close()

    return group


def make_report(phlegm, dyn_df, group, cmp, budget_df, param_df, robust_summary, output_dir):
    sample123 = dyn_df[dyn_df["样本ID"].isin([1, 2, 3])][
        [
            "样本ID",
            "初始痰湿积分",
            "活动总分",
            "允许最大活动强度",
            "NSGA2_6个月末痰湿积分",
            "NSGA2_6个月总成本",
            "NSGA2_强度序列",
            "NSGA2_频率序列",
        ]
    ]

    report = f"""# C题第三问 独立运行版结果报告

## 1. 数据概况
- 第三问研究对象：体质标签=5的痰湿体质患者。
- 痰湿质患者数量：{len(phlegm)}例。
- 缺失值处理：数值变量采用中位数填补，类别变量采用众数填补；若无缺失则不改变原值。
- 异常值处理：IQR法标记异常值；考虑慢病管理场景，不直接删除异常值。

## 2. 模型思想
第三问建立为多目标混合整数规划思想下的个体化干预优化问题：

- 决策变量：每个月活动强度 k_t 与每周训练频率 f_t；
- 约束条件：年龄约束、活动能力约束、预算约束、训练频率约束；
- 目标1：最小化6个月末痰湿积分；
- 目标2：最小化6个月总成本；
- 求解方法：Pareto非支配筛选的动态优化算法；
- 校验方法：固定强度-固定频率完全枚举基准。

## 3. 样本1、2、3方案
{sample123.to_markdown(index=False)}

## 4. 按允许最大活动强度分组结果
{group.to_markdown(index=False)}

## 5. 动态方案与固定枚举基准对比
- 动态方案不劣于固定枚举的比例：{cmp["动态方案是否不劣于固定枚举"].mean():.2%}
- 动态方案相对固定枚举的平均末期积分改善：{cmp["末期积分改善_动态相对固定枚举"].mean():.4f} 分
- 动态方案相对固定枚举的平均成本变化：{cmp["成本增加_动态相对固定枚举"].mean():.2f} 元

## 6. 预算敏感性分析
{budget_df.to_markdown(index=False)}

## 7. 参数敏感性分析
{param_df.to_markdown(index=False)}

## 8. 噪声鲁棒性分析
{robust_summary.to_markdown(index=False)}

## 9. 结论
第三问的关键不是给所有患者一个统一方案，而是在年龄、活动能力与预算约束下，动态匹配活动强度和训练频率。
结果表明，允许最大活动强度越高，通常能获得更低的6个月末痰湿积分，但成本也更接近预算上限。
"""
    report_path = output_dir / "C题第三问_独立运行版结果报告.md"
    report_path.write_text(report, encoding="utf-8")


def make_zip(output_dir):
    timestamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    zip_path = output_dir.parent / f"C题第三问_独立运行版全套输出_{timestamp}.zip"

    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        for p in output_dir.rglob("*"):
            if p.is_file():
                zf.write(p, arcname=str(p.relative_to(output_dir.parent)))

    return zip_path


# ============================================================
# 8. 主程序
# ============================================================
def main():
    parser = argparse.ArgumentParser(description="MathorCup C题第三问独立运行脚本")
    parser.add_argument("--input", type=str, default=INPUT_XLSX, help="附件1：样例数据.xlsx 的路径")
    parser.add_argument("--output", type=str, default=OUTPUT_DIR, help="输出文件夹路径")
    parser.add_argument("--budget", type=float, default=DEFAULT_BUDGET, help="6个月总预算上限")
    parser.add_argument("--keep", type=int, default=250, help="动态优化每月保留的Pareto状态数，越大越精细但越慢")
    args = parser.parse_args()

    input_xlsx = Path(args.input)
    output_dir = Path(args.output)
    ensure_dir(output_dir)

    print("=" * 70)
    print("C题第三问 独立运行脚本开始")
    print("=" * 70)
    print(f"输入文件：{input_xlsx}")
    print(f"输出目录：{output_dir}")
    print(f"预算上限：{args.budget}")
    print(f"Pareto状态保留数：{args.keep}")
    print("=" * 70)

    phlegm, missing_report, outlier_report = preprocess_data(input_xlsx, output_dir)

    enum_df, enum_month_df = run_fixed_enum(phlegm, output_dir, budget=args.budget)

    dyn_df, dyn_month_df, pareto_df = run_dynamic_optimization(
        phlegm, output_dir, budget=args.budget, keep=args.keep
    )

    cmp = compare_dynamic_with_enum(dyn_df, enum_df, output_dir)

    budget_df = run_budget_sensitivity(phlegm, output_dir)

    param_df = run_parameter_sensitivity(phlegm, output_dir)

    robust_df, robust_summary = run_noise_robustness(phlegm, enum_df, output_dir, n_trials=30)

    group = plot_results(dyn_df, dyn_month_df, pareto_df, cmp, budget_df, param_df, output_dir)

    make_report(phlegm, dyn_df, group, cmp, budget_df, param_df, robust_summary, output_dir)

    zip_path = make_zip(output_dir)

    print("=" * 70)
    print("全部完成！")
    print(f"输出目录：{output_dir}")
    print(f"压缩包：{zip_path}")
    print("=" * 70)

    sample = dyn_df[dyn_df["样本ID"].isin([1, 2, 3])][
        [
            "样本ID",
            "初始痰湿积分",
            "允许最大活动强度",
            "NSGA2_6个月末痰湿积分",
            "NSGA2_6个月总成本",
            "NSGA2_强度序列",
            "NSGA2_频率序列",
        ]
    ]
    print("样本1、2、3结果：")
    print(sample.to_string(index=False))


if __name__ == "__main__":
    main()
