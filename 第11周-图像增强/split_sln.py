# -*- coding: utf-8 -*-
"""把一个多项目解决方案拆成三个独立 .sln（每个只含一个项目），放在工程根目录。"""
import re
import uuid
from pathlib import Path

ROOT = Path(r"G:\Desktop\WorkBuddy\2026-11-11-15-33-56\week11-homework")
CPP_TYPE = "{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}"

projects = [
    ("ex1_gamma", "ex1_gamma\\ex1_gamma.vcxproj"),
    ("ex2_histogram", "ex2_histogram\\ex2_histogram.vcxproj"),
    ("ex3_hidden", "ex3_hidden\\ex3_hidden.vcxproj"),
]

def make_sln(name, proj_rel, project_guid):
    solution_guid = "{" + str(uuid.uuid4()).upper() + "}"
    lines = [
        "Microsoft Visual Studio Solution File, Format Version 12.00",
        "# Visual Studio Version 17",
        "VisualStudioVersion = 17.0.31903.59",
        "MinimumVisualStudioVersion = 10.0.40219.1",
        f'Project("{CPP_TYPE}") = "{name}", "{proj_rel}", "{project_guid}"',
        "EndProject",
        "Global",
        "\tGlobalSection(SolutionConfigurationPlatforms) = preSolution",
        "\t\tDebug|x64 = Debug|x64",
        "\t\tRelease|x64 = Release|x64",
        "\tEndGlobalSection",
        "\tGlobalSection(ProjectConfigurationPlatforms) = postSolution",
        f"\t\t{project_guid}.Debug|x64.ActiveCfg = Debug|x64",
        f"\t\t{project_guid}.Debug|x64.Build.0 = Debug|x64",
        f"\t\t{project_guid}.Release|x64.ActiveCfg = Release|x64",
        f"\t\t{project_guid}.Release|x64.Build.0 = Release|x64",
        "\tEndGlobalSection",
        "\tGlobalSection(SolutionProperties) = preSolution",
        "\t\tHideSolutionNode = FALSE",
        "\tEndGlobalSection",
        "\tGlobalSection(ExtensibilityGlobals) = postSolution",
        f"\t\tSolutionGuid = {solution_guid}",
        "\tEndGlobalSection",
        "EndGlobal",
    ]
    return "\n".join(lines)

for name, proj_rel in projects:
    vcxproj = ROOT / proj_rel.replace("\\", "/")
    text = vcxproj.read_text(encoding="utf-8")
    m = re.search(r"<ProjectGuid>(.*?)</ProjectGuid>", text)
    if not m:
        raise RuntimeError(f"ProjectGuid not found in {vcxproj}")
    guid = m.group(1)
    sln_path = ROOT / f"{name}.sln"
    sln_path.write_text(make_sln(name, proj_rel, guid), encoding="utf-8")
    print(f"OK  {sln_path.name}  ->  {proj_rel}  {guid}")

# 删除旧的多项目解决方案
old = ROOT / "Week11-ImageProcessing.sln"
if old.exists():
    old.unlink()
    print(f"Removed old combined solution: {old.name}")
