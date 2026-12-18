# -*- coding: utf-8 -*-
"""生成 VS2026 解决方案：1 个 .sln + 3 个独立 C++ 项目（含 OpenCV 配置）。"""
import uuid
from pathlib import Path

ROOT = Path(r"G:\Desktop\WorkBuddy\2026-11-11-15-33-56\week11-homework")
OCV_INC = r"D:\OpenCV\opencv\build\include"
OCV_LIB = r"D:\OpenCV\opencv\build\x64\vc15\lib"
OCV_BIN = r"D:\OpenCV\opencv\build\x64\vc15\bin"
DLL = "opencv_world460.dll"
DLLD = "opencv_world460d.lib"
DLLR = "opencv_world460.lib"

projects = [
    ("ex1_gamma", "ex1_gamma_correction.cpp", "gamma 矫正：逐像素遍历 + 查表法"),
    ("ex2_histogram", "ex2_color_histogram_equalization.cpp", "3 通道直方图均衡"),
    ("ex3_hidden", "ex3_hidden_info.cpp", "gamma 矫正找隐藏信息"),
]

def guid():
    return "{" + str(uuid.uuid4()).upper() + "}"

name_to_guid = {p[0]: guid() for p in projects}
sln_guid = guid()

# ---------- 生成 .sln ----------
sln = []
sln.append("Microsoft Visual Studio Solution File, Format Version 12.00")
sln.append("# Visual Studio Version 17")
sln.append("VisualStudioVersion = 17.0.31903.59")
sln.append("MinimumVisualStudioVersion = 10.0.40219.1")
CPP_TYPE = "{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}"
for name, src, desc in projects:
    sln.append(f'Project("{CPP_TYPE}") = "{name}", "{name}\\{name}.vcxproj", "{name_to_guid[name]}"')
    sln.append("EndProject")
sln.append("Global")
sln.append("\tGlobalSection(SolutionConfigurationPlatforms) = preSolution")
sln.append("\t\tDebug|x64 = Debug|x64")
sln.append("\t\tRelease|x64 = Release|x64")
sln.append("\tEndGlobalSection")
sln.append("\tGlobalSection(ProjectConfigurationPlatforms) = postSolution")
for name, _, _ in projects:
    g = name_to_guid[name]
    sln.append(f"\t\t{g}.Debug|x64.ActiveCfg = Debug|x64")
    sln.append(f"\t\t{g}.Debug|x64.Build.0 = Debug|x64")
    sln.append(f"\t\t{g}.Release|x64.ActiveCfg = Release|x64")
    sln.append(f"\t\t{g}.Release|x64.Build.0 = Release|x64")
sln.append("\tEndGlobalSection")
sln.append("\tGlobalSection(SolutionProperties) = preSolution")
sln.append("\t\tHideSolutionNode = FALSE")
sln.append("\tEndGlobalSection")
sln.append("\tGlobalSection(ExtensibilityGlobals) = postSolution")
sln.append(f"\t\tSolutionGuid = {sln_guid}")
sln.append("\tEndGlobalSection")
sln.append("EndGlobal")
(ROOT / "Week11-ImageProcessing.sln").write_text("\n".join(sln), encoding="utf-8")

# ---------- 生成 .vcxproj 模板 ----------
def make_vcxproj(name, src, project_guid):
    return f'''<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="Debug|x64">
      <Configuration>Debug</Configuration>
      <Platform>x64</Platform>
    </ProjectConfiguration>
    <ProjectConfiguration Include="Release|x64">
      <Configuration>Release</Configuration>
      <Platform>x64</Platform>
    </ProjectConfiguration>
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <VCProjectVersion>17.0</VCProjectVersion>
    <ProjectGuid>{project_guid}</ProjectGuid>
    <RootNamespace>{name}</RootNamespace>
    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
    <ProjectName>{name}</ProjectName>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Debug|x64'" Label="Configuration">
    <ConfigurationType>Application</ConfigurationType>
    <UseDebugLibraries>true</UseDebugLibraries>
    <PlatformToolset>v145</PlatformToolset>
    <CharacterSet>MultiByte</CharacterSet>
  </PropertyGroup>
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'" Label="Configuration">
    <ConfigurationType>Application</ConfigurationType>
    <UseDebugLibraries>false</UseDebugLibraries>
    <PlatformToolset>v145</PlatformToolset>
    <CharacterSet>MultiByte</CharacterSet>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />
  <ImportGroup Label="ExtensionSettings" />
  <ImportGroup Label="PropertySheets" Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">
    <Import Project="$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
  <ImportGroup Label="PropertySheets" Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <Import Project="$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
  <PropertyGroup Label="UserMacros" />
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">
    <OutDir>$(SolutionDir)bin\\$(Configuration)\\</OutDir>
    <IntDir>$(SolutionDir)obj\\$(ProjectName)\\$(Configuration)\\</IntDir>
    <LocalDebuggerWorkingDirectory>$(SolutionDir)</LocalDebuggerWorkingDirectory>
    <LocalDebuggerEnvironment>PATH={OCV_BIN};$(PATH)</LocalDebuggerEnvironment>
  </PropertyGroup>
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <OutDir>$(SolutionDir)bin\\$(Configuration)\\</OutDir>
    <IntDir>$(SolutionDir)obj\\$(ProjectName)\\$(Configuration)\\</IntDir>
    <LocalDebuggerWorkingDirectory>$(SolutionDir)</LocalDebuggerWorkingDirectory>
    <LocalDebuggerEnvironment>PATH={OCV_BIN};$(PATH)</LocalDebuggerEnvironment>
  </PropertyGroup>
  <ItemDefinitionGroup Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">
    <ClCompile>
      <WarningLevel>Level3</WarningLevel>
      <SDLCheck>true</SDLCheck>
      <PreprocessorDefinitions>_DEBUG;_CONSOLE;%(PreprocessorDefinitions)</PreprocessorDefinitions>
      <AdditionalIncludeDirectories>{OCV_INC};%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
      <LanguageStandard>stdcpp17</LanguageStandard>
    </ClCompile>
    <Link>
      <SubSystem>Console</SubSystem>
      <GenerateDebugInformation>true</GenerateDebugInformation>
      <AdditionalLibraryDirectories>{OCV_LIB};%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>
      <AdditionalDependencies>{DLLD};%(AdditionalDependencies)</AdditionalDependencies>
    </Link>
    <PostBuildEvent>
      <Command>if not exist "$(OutDir){DLL}" copy /Y "{OCV_BIN}\\{DLL}" "$(OutDir)" &gt;nul</Command>
    </PostBuildEvent>
  </ItemDefinitionGroup>
  <ItemDefinitionGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <ClCompile>
      <WarningLevel>Level3</WarningLevel>
      <SDLCheck>true</SDLCheck>
      <PreprocessorDefinitions>_CONSOLE;%(PreprocessorDefinitions)</PreprocessorDefinitions>
      <AdditionalIncludeDirectories>{OCV_INC};%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
      <LanguageStandard>stdcpp17</LanguageStandard>
    </ClCompile>
    <Link>
      <SubSystem>Console</SubSystem>
      <GenerateDebugInformation>false</GenerateDebugInformation>
      <AdditionalLibraryDirectories>{OCV_LIB};%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>
      <AdditionalDependencies>{DLLR};%(AdditionalDependencies)</AdditionalDependencies>
    </Link>
    <PostBuildEvent>
      <Command>if not exist "$(OutDir){DLL}" copy /Y "{OCV_BIN}\\{DLL}" "$(OutDir)" &gt;nul</Command>
    </PostBuildEvent>
  </ItemDefinitionGroup>
  <ItemGroup>
    <ClCompile Include="..\\{src}" />
  </ItemGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />
  <ImportGroup Label="ExtensionTargets" />
</Project>'''

FILTER_TPL = '''<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup>
    <Filter Include="Source Files">
      <UniqueIdentifier>{{4FC737F1-C7A5-4376-A066-2A32D752A2FF}}</UniqueIdentifier>
      <Extensions>cpp;c;cc;cxx;def;odl;idl;hpj;bat;asm;asmx</Extensions>
    </Filter>
  </ItemGroup>
  <ItemGroup>
    <ClCompile Include="..\\{src}">
      <Filter>Source Files</Filter>
    </ClCompile>
  </ItemGroup>
</Project>'''

for name, src, desc in projects:
    d = ROOT / name
    d.mkdir(exist_ok=True)
    (d / f"{name}.vcxproj").write_text(make_vcxproj(name, src, name_to_guid[name]), encoding="utf-8")
    (d / f"{name}.vcxproj.filters").write_text(FILTER_TPL.format(src=src), encoding="utf-8")

print("Generated solution and projects:")
print("  Week11-ImageProcessing.sln")
for name, _, _ in projects:
    print(f"  {name}\\{name}.vcxproj")
