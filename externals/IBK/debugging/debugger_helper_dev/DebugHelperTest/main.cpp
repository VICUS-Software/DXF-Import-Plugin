/*	Test application for the Qt Creator debugging helpers of IBK types
	(see IBK/debugging/personaltypes.py).

	Usage:
	1. Build in Debug mode.
	2. Set breakpoints at the lines marked with "BREAKPOINT".
	3. Inspect the variables in the "Locals" view and compare the displayed
	   values with the "expected" comments (also printed to the console).

	The test cases cover regular values, default-constructed (empty) objects,
	edge cases and IBK types embedded in containers, arrays, structs, and
	accessed through pointers/references.
*/

#include <iostream>
#include <vector>
#include <map>
#include <limits>

#include <IBK_Unit.h>
#include <IBK_Flag.h>
#include <IBK_Parameter.h>
#include <IBK_IntPara.h>
#include <IBK_Color.h>
#include <IBK_rectangle.h>
#include <IBK_cuboid.h>
#include <IBK_UnitList.h>
#include <IBK_Exception.h>

/*! Mimics a typical model class with IBK parameter/flag arrays, as used throughout VICUS/NANDRAD. */
struct ModelData {
	enum para_t {
		P_Thickness,
		P_Conductivity,
		P_Temperature,
		NUM_P
	};
	enum flag_t {
		F_Active,
		F_Adiabatic,
		NUM_F
	};

	IBK::Parameter	m_para[NUM_P];
	IBK::Flag		m_flag[NUM_F];
	IBK::Unit		m_outputUnit;
};


// Called with const references/pointers - check helper output in the callee's Locals view.
void inspectByReference(const IBK::Unit & u, const IBK::Flag & f, const IBK::Parameter & p,
						const IBK::Parameter * pPtr)
{
	// BREAKPOINT 3: helpers must work for references and pointers
	std::cout << "  ref unit  : " << u.name() << "\n"
			  << "  ref flag  : " << f.name() << " = " << f.isEnabled() << "\n"
			  << "  ref para  : " << p.toString() << "\n"
			  << "  ptr para  : " << pPtr->toString() << std::endl;
}


void printParameter(const char * varName, const IBK::Parameter & p) {
	std::cout << "  " << varName << " -> name='" << p.name << "' SI value=" << p.value
			  << " IO_unit='" << p.IO_unit.name() << "' (id " << p.IO_unit.id() << ")";
	if (p.IO_unit.id() != 0)
		std::cout << " => expected display: \"" << p.name << ": " << p.get_value() << " " << p.IO_unit.name() << "\"";
	std::cout << std::endl;
}


int main() {
#define SIMPLE_TEST
#ifdef SIMPLE_TEST

	// *** IBK::Unit ***

	IBK::Unit unitDefault;						// id 0 - undefined
	IBK::Unit unitMeter("m");

	// *** IBK::Flag ***

	IBK::Flag flagDefault;						// empty name, false
	IBK::Flag flagTrue("EnableMoisture", true);
	// *** IBK::Parameter ***

	IBK::Parameter paraDefault;											// empty
	IBK::Parameter paraTemperature("Temperature", 20, "C");			// SI value 293.15 K
	IBK::Parameter paraNoUnit("Factor", 42);							// no unit (id 0)
	IBK::Parameter paraNoName("", 1.5, "m");							// unit, but no name

	ModelData model;
	model.m_para[ModelData::P_Thickness].set("Thickness", 0.2, IBK::Unit("m"));
	model.m_para[ModelData::P_Conductivity].set("Conductivity", 1.5, IBK::Unit("W/mK"));
	// P_Temperature stays empty
	model.m_flag[ModelData::F_Active].set("Active", true);
	// F_Adiabatic stays empty
	model.m_outputUnit.set("kWh");

	// *** IBK::IntPara ***

	IBK::IntPara intParaDefault;										// <empty>
	IBK::IntPara intParaCount("Count", 12);								// Count: 12
	IBK::IntPara intParaNoName("", -3);									// <no name>: -3

	// *** IBK::Color ***

	IBK::Color colorDefault;											// #00000000 (transparent black)
	IBK::Color colorOpaque(255, 128, 0);								// #ff8000
	IBK::Color colorAlpha(18, 52, 86, 120);								// #78123456
	IBK::Color colorNamed = IBK::Color::fromHtml("#4080c0");			// #4080c0
	colorNamed.m_name = "Wall";											// #4080c0  (Wall)

	// *** IBK::rectangle / IBK::cuboid ***

	IBK::rectangle<int> rectInt(1, 2, 30, 40);							// [1, 2] - [30, 40]
	IBK::rectangle<double> rectDouble(0.5, -1.25, 10, 2e-3);			// [0.5, -1.25] - [10, 0.002]
	IBK::cuboid<unsigned int> cuboidUInt(1, 2, 3, 4, 5, 6);				// [1, 2, 5] - [3, 4, 6]
	IBK::cuboid<double> cuboidDouble(0.1, 0.2, 0.3, 0.4, 0.5, 0.6);		// [0.1, 0.2, 0.5] - [0.3, 0.4, 0.6]

#else
	try {
		// *** IBK::Unit ***

		IBK::Unit unitDefault;						// id 0 - undefined
		IBK::Unit unitMeter("m");
		IBK::Unit unitCelsius("C");
		IBK::Unit unitUValue("W/m2K");
		IBK::Unit unitPercent("%");
		IBK::Unit unitDensity("kg/m3");
		IBK::Unit unitById(unitCelsius.id());		// constructed by id
		IBK::Unit unitCopy = unitMeter;				// copy
		IBK::Unit unitCleared("mm");
		unitCleared.clear();						// id reset to 0 - with m_name, the name member is stale!

		std::cout << "Units:\n"
				  << "  unitDefault  = '" << unitDefault.name() << "' (id " << unitDefault.id() << ")\n"
				  << "  unitMeter    = '" << unitMeter.name() << "'\n"
				  << "  unitCelsius  = '" << unitCelsius.name() << "'\n"
				  << "  unitUValue   = '" << unitUValue.name() << "'\n"
				  << "  unitPercent  = '" << unitPercent.name() << "'\n"
				  << "  unitDensity  = '" << unitDensity.name() << "'\n"
				  << "  unitById     = '" << unitById.name() << "'\n"
				  << "  unitCopy     = '" << unitCopy.name() << "'\n"
				  << "  unitCleared  = '" << unitCleared.name() << "' (id " << unitCleared.id() << ")\n";

		// *** IBK::Flag ***

		IBK::Flag flagDefault;						// empty name, false
		IBK::Flag flagTrue("EnableMoisture", true);
		IBK::Flag flagFalse("EnableAirFlow", false);
		IBK::Flag flagNoNameTrue("", true);			// edge case: empty name, but state true
		IBK::Flag flagLongName("A_very_long_flag_name_to_check_string_display_with_more_than_fifteen_characters", true);
		IBK::Flag flagUmlaut("Lüftung_aktiv", true);	// UTF-8 name
		IBK::Flag flagCleared("WillBeCleared", true);
		flagCleared.clear();

		std::cout << "Flags:\n"
				  << "  flagDefault    = '" << flagDefault.name() << "' " << flagDefault.isEnabled() << "\n"
				  << "  flagTrue       = '" << flagTrue.name() << "' " << flagTrue.isEnabled() << "\n"
				  << "  flagFalse      = '" << flagFalse.name() << "' " << flagFalse.isEnabled() << "\n"
				  << "  flagNoNameTrue = '" << flagNoNameTrue.name() << "' (state true, isEnabled() " << flagNoNameTrue.isEnabled() << ")\n"
				  << "  flagLongName   = '" << flagLongName.name() << "'\n"
				  << "  flagUmlaut     = '" << flagUmlaut.name() << "'\n"
				  << "  flagCleared    = '" << flagCleared.name() << "'\n";

		// *** IBK::Parameter ***

		IBK::Parameter paraDefault;											// empty
		IBK::Parameter paraTemperature("Temperature", 20, "C");			// SI value 293.15 K
		IBK::Parameter paraThickness("Thickness", 25, "mm");				// SI value 0.025 m
		IBK::Parameter paraUValue("UValue", 0.35, unitUValue);
		IBK::Parameter paraRH("RelativeHumidity", 80, "%");					// SI value 0.8 ---
		IBK::Parameter paraNoUnit("Factor", 42);							// no unit (id 0)
		IBK::Parameter paraNoName("", 1.5, "m");							// unit, but no name
		IBK::Parameter paraNegative("MinTemperature", -12.5, "C");
		IBK::Parameter paraSmall("Diffusivity", 1.234e-9, "m2/s");
		IBK::Parameter paraLarge("Pressure", 101325, "Pa");
		IBK::Parameter paraNaN("NotANumber", std::numeric_limits<double>::quiet_NaN(), "m");
		IBK::Parameter paraUmlaut("Wärmeleitfähigkeit", 1.2, "W/mK");
		IBK::Parameter paraSqrt("SqrtTime", 2, "sqrt(h)");					// special conversion, SI value 14400 s
		IBK::Parameter paraLog("LogConcentration", 1.5, "log(g/m3)");		// special conversion
		IBK::Parameter paraChanged("Length", 1, "m");
		paraChanged.IO_unit = IBK::Unit("cm");								// same value, other IO unit => "Length: 100 cm"

		std::cout << "Parameters:\n";
		printParameter("paraDefault    ", paraDefault);
		printParameter("paraTemperature", paraTemperature);
		printParameter("paraThickness  ", paraThickness);
		printParameter("paraUValue     ", paraUValue);
		printParameter("paraRH         ", paraRH);
		printParameter("paraNoUnit     ", paraNoUnit);
		printParameter("paraNoName     ", paraNoName);
		printParameter("paraNegative   ", paraNegative);
		printParameter("paraSmall      ", paraSmall);
		printParameter("paraLarge      ", paraLarge);
		printParameter("paraNaN        ", paraNaN);
		printParameter("paraUmlaut     ", paraUmlaut);
		printParameter("paraSqrt       ", paraSqrt);
		printParameter("paraLog        ", paraLog);
		printParameter("paraChanged    ", paraChanged);

		// BREAKPOINT 1: all plain local variables are initialized here
		std::cout << std::endl;

		// *** Containers, arrays and structs ***

		std::vector<IBK::Unit> unitVec = { unitMeter, unitCelsius, unitDefault };
		std::vector<IBK::Flag> flagVec = { flagTrue, flagFalse, flagDefault };
		std::vector<IBK::Parameter> paraVec = { paraTemperature, paraThickness, paraDefault };
		std::map<std::string, IBK::Parameter> paraMap;
		paraMap["T"] = paraTemperature;
		paraMap["d"] = paraThickness;

		ModelData model;
		model.m_para[ModelData::P_Thickness].set("Thickness", 0.2, IBK::Unit("m"));
		model.m_para[ModelData::P_Conductivity].set("Conductivity", 1.5, IBK::Unit("W/mK"));
		// P_Temperature stays empty
		model.m_flag[ModelData::F_Active].set("Active", true);
		// F_Adiabatic stays empty
		model.m_outputUnit.set("kWh");

		IBK::Parameter * paraPtr = &paraThickness;
		IBK::Parameter * paraNullPtr = nullptr;
		IBK::Parameter * paraHeap = new IBK::Parameter("HeapParameter", 3.5, "kW");
		const IBK::Parameter & paraRef = paraTemperature;

		std::cout << "Containers: unitVec " << unitVec.size() << ", flagVec " << flagVec.size()
				  << ", paraVec " << paraVec.size() << ", paraMap " << paraMap.size() << "\n"
				  << "  model.m_para[P_Thickness] = " << model.m_para[ModelData::P_Thickness].toString() << "\n"
				  << "  paraPtr = " << paraPtr->toString() << ", paraNullPtr = " << paraNullPtr
				  << ", paraHeap = " << paraHeap->toString() << ", paraRef = " << paraRef.toString() << "\n";

		// BREAKPOINT 2: check containers, struct members, pointers
		std::cout << std::endl;

		std::cout << "By reference:\n";
		inspectByReference(unitCelsius, flagTrue, paraTemperature, paraPtr);

		// *** Modifications while stepping ***

		// step over these lines and watch the values change in the Locals view
		flagFalse.set("EnableAirFlow", true);
		paraTemperature.set(25, IBK::Unit("C"));
		paraTemperature.IO_unit = IBK::Unit("K");
		unitDefault.set("s");
		paraDefault.set("NowDefined", 7, IBK::Unit("h"));

		// BREAKPOINT 4: after modifications
		std::cout << "\nAfter modification:\n";
		printParameter("paraTemperature", paraTemperature);
		printParameter("paraDefault    ", paraDefault);
		std::cout << "  flagFalse = '" << flagFalse.name() << "' " << flagFalse.isEnabled() << "\n"
				  << "  unitDefault = '" << unitDefault.name() << "'\n";

		delete paraHeap;
	}
	catch (IBK::Exception & ex) {
		ex.writeMsgStackToError();
		return EXIT_FAILURE;
	}
#endif
	return EXIT_SUCCESS;
}
