"""Generate an STM32CubeIDE .cproject (Debug + Release) for keypad_lock."""
import random, sys

random.seed(401)
def rid():
    return str(random.randint(100000000, 2147483647))

P = "com.st.stm32cube.ide.mcu.gnu.managedbuild"
PROJ = "keypad_lock"
MCU = "STM32F401RETx"
BOARD = "NUCLEO-F401RE"
LD = "${workspace_loc:/${ProjName}/STM32F401RETX_FLASH.ld}"
SYMS = ["NUCLEO_F401RE", "STM32", "STM32F4", "STM32F401RETx"]

def opt(sc, value=None, vtype="string", children=None, extra=""):
    v = f' value="{value}"' if value is not None else ""
    head = f'<option id="{sc}.{rid()}"{extra} superClass="{sc}"{v} valueType="{vtype}"'
    if children:
        inner = "".join(f'<listOptionValue builtIn="false" value="{c}"/>' for c in children)
        return f"{head}>{inner}</option>"
    return head + "/>"

def config(kind):
    debug = kind == "debug"
    name = "Debug" if debug else "Release"
    cfg = f"{P}.config.exe.{kind}.{rid()}"
    syms = (["DEBUG"] if debug else []) + SYMS
    dbg = "g3" if debug else "g0"
    copt = f"{P}.tool.c.compiler.option.optimization.level"
    copt_xml = "" if debug else opt(copt, f"{copt}.value.os", "enumerated", extra=' useByScannerDiscovery="false"')
    tc = f"""
					<folderInfo id="{cfg}." name="/" resourcePath="">
						<toolChain id="{P}.toolchain.exe.{kind}.{rid()}" name="MCU ARM GCC" superClass="{P}.toolchain.exe.{kind}">
							{opt(f"{P}.option.internal.toolchain.type", f"{P}.prefernce.toolchain.type.gnu-tools-for-stm32", extra=' name="Internal Toolchain Type"')}
							{opt(f"{P}.option.target_mcu", MCU, extra=' name="MCU"')}
							{opt(f"{P}.option.target_cpuid", "0", extra=' name="CPU"')}
							{opt(f"{P}.option.target_coreid", "0", extra=' name="Core"')}
							{opt(f"{P}.option.floatabi", f"{P}.option.floatabi.value.hard", "enumerated", extra=' name="Floating-point ABI"')}
							{opt(f"{P}.option.fpu", f"{P}.option.fpu.value.fpv4-sp-d16", "enumerated", extra=' name="Floating-point unit"')}
							{opt(f"{P}.option.target_board", BOARD, extra=' name="Board"')}
							<targetPlatform archList="all" binaryParser="org.eclipse.cdt.core.ELF" id="{P}.targetplatform.{rid()}" isAbstract="false" osList="all" superClass="{P}.targetplatform"/>
							<builder buildPath="${{workspace_loc:/{PROJ}}}/{name}" id="{P}.builder.{rid()}" keepEnvironmentInBuildfile="false" managedBuildOn="true" name="Gnu Make Builder" parallelBuildOn="true" parallelizationNumber="optimal" superClass="{P}.builder"/>
							<tool id="{P}.tool.assembler.{rid()}" name="MCU GCC Assembler" superClass="{P}.tool.assembler">
								{opt(f"{P}.tool.assembler.option.debuglevel", f"{P}.tool.assembler.option.debuglevel.value.{dbg}", "enumerated")}
								{opt(f"{P}.tool.assembler.option.definedsymbols", None, "definedSymbols", syms[:1] if debug else None) if debug else ""}
								<inputType id="{P}.tool.assembler.input.{rid()}" superClass="{P}.tool.assembler.input"/>
							</tool>
							<tool id="{P}.tool.c.compiler.{rid()}" name="MCU GCC Compiler" superClass="{P}.tool.c.compiler">
								{opt(f"{P}.tool.c.compiler.option.debuglevel", f"{P}.tool.c.compiler.option.debuglevel.value.{dbg}", "enumerated")}
								{copt_xml}
								{opt(f"{P}.tool.c.compiler.option.definedsymbols", None, "definedSymbols", syms)}
								{opt(f"{P}.tool.c.compiler.option.includepaths", None, "includePath", ["../Core/Inc"])}
								<inputType id="{P}.tool.c.compiler.input.c.{rid()}" superClass="{P}.tool.c.compiler.input.c"/>
							</tool>
							<tool id="{P}.tool.cpp.compiler.{rid()}" name="MCU G++ Compiler" superClass="{P}.tool.cpp.compiler">
								{opt(f"{P}.tool.cpp.compiler.option.debuglevel", f"{P}.tool.cpp.compiler.option.debuglevel.value.{dbg}", "enumerated")}
							</tool>
							<tool id="{P}.tool.c.linker.{rid()}" name="MCU GCC Linker" superClass="{P}.tool.c.linker">
								{opt(f"{P}.tool.c.linker.option.script", LD)}
							</tool>
							<tool id="{P}.tool.cpp.linker.{rid()}" name="MCU G++ Linker" superClass="{P}.tool.cpp.linker">
								{opt(f"{P}.tool.cpp.linker.option.script", LD)}
							</tool>
							<tool id="{P}.tool.archiver.{rid()}" name="MCU GCC Archiver" superClass="{P}.tool.archiver"/>
							<tool id="{P}.tool.size.{rid()}" name="MCU Size" superClass="{P}.tool.size"/>
							<tool id="{P}.tool.objdump.listfile.{rid()}" name="MCU Output Converter list file" superClass="{P}.tool.objdump.listfile"/>
							<tool id="{P}.tool.objcopy.hex.{rid()}" name="MCU Output Converter Hex" superClass="{P}.tool.objcopy.hex">
							</tool>
							<tool id="{P}.tool.objcopy.binary.{rid()}" name="MCU Output Converter Binary" superClass="{P}.tool.objcopy.binary">
							</tool>
							<tool id="{P}.tool.objcopy.verilog.{rid()}" name="MCU Output Converter Verilog" superClass="{P}.tool.objcopy.verilog"/>
							<tool id="{P}.tool.objcopy.srec.{rid()}" name="MCU Output Converter Motorola S-rec" superClass="{P}.tool.objcopy.srec"/>
							<tool id="{P}.tool.objcopy.symbolsrec.{rid()}" name="MCU Output Converter Motorola S-rec with symbols" superClass="{P}.tool.objcopy.symbolsrec"/>
						</toolChain>
					</folderInfo>"""
    return f"""		<cconfiguration id="{cfg}">
			<storageModule buildSystemId="org.eclipse.cdt.managedbuilder.core.configurationDataProvider" id="{cfg}" moduleId="org.eclipse.cdt.core.settings" name="{name}">
				<externalSettings/>
				<extensions>
					<extension id="org.eclipse.cdt.core.ELF" point="org.eclipse.cdt.core.BinaryParser"/>
					<extension id="org.eclipse.cdt.core.GASErrorParser" point="org.eclipse.cdt.core.ErrorParser"/>
					<extension id="org.eclipse.cdt.core.GLDErrorParser" point="org.eclipse.cdt.core.ErrorParser"/>
					<extension id="org.eclipse.cdt.core.GCCErrorParser" point="org.eclipse.cdt.core.ErrorParser"/>
				</extensions>
			</storageModule>
			<storageModule moduleId="cdtBuildSystem" version="4.0.0">
				<configuration artifactExtension="elf" artifactName="${{ProjName}}" buildArtefactType="org.eclipse.cdt.build.core.buildArtefactType.exe" buildProperties="org.eclipse.cdt.build.core.buildArtefactType=org.eclipse.cdt.build.core.buildArtefactType.exe,org.eclipse.cdt.build.core.buildType=org.eclipse.cdt.build.core.buildType.{kind}" cleanCommand="rm -rf" description="" id="{cfg}" name="{name}" parent="{P}.config.exe.{kind}">{tc}
					<sourceEntries>
						<entry flags="VALUE_WORKSPACE_PATH|RESOLVED" kind="sourcePath" name="Core"/>
					</sourceEntries>
				</configuration>
			</storageModule>
			<storageModule moduleId="org.eclipse.cdt.core.externalSettings"/>
		</cconfiguration>
"""

out = f"""<?xml version="1.0" encoding="UTF-8" standalone="no"?>
<?fileVersion 4.0.0?><cproject storage_type_id="org.eclipse.cdt.core.XmlProjectDescriptionStorage">
	<storageModule moduleId="org.eclipse.cdt.core.settings">
{config("debug")}{config("release")}	</storageModule>
	<storageModule moduleId="cdtBuildSystem" version="4.0.0">
		<project id="{PROJ}.null.{rid()}" name="{PROJ}"/>
	</storageModule>
	<storageModule moduleId="scannerConfiguration">
		<autodiscovery enabled="true" problemReportingEnabled="true" selectedProfileId=""/>
	</storageModule>
	<storageModule moduleId="org.eclipse.cdt.core.LanguageSettingsProviders"/>
	<storageModule moduleId="refreshScope" versionNumber="2">
		<configuration configurationName="Debug">
			<resource resourceType="PROJECT" workspacePath="/{PROJ}"/>
		</configuration>
		<configuration configurationName="Release">
			<resource resourceType="PROJECT" workspacePath="/{PROJ}"/>
		</configuration>
	</storageModule>
	<storageModule moduleId="org.eclipse.cdt.make.core.buildtargets"/>
</cproject>
"""
# drop blank lines left by optional options
out = "\n".join(l for l in out.splitlines() if l.strip()) + "\n"
open(sys.argv[1], "w").write(out)
