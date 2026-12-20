############################################################################
#
# Qt Creator debugging helpers for IBK library types.
#
# Usage:
#   Qt Creator -> Preferences -> Debugger -> Locals & Expressions ->
#   "Extra Debugging Helpers": select this file.
#
#   IMPORTANT: The file must NOT be named "personaltypes.py" when used as extra
#   debugging helper. Qt Creator ships its own (empty) personaltypes.py and imports
#   all helper files as Python modules *by name* - a second module with the
#   same name is silently ignored (the already imported module is reused).
#
# Supported types: IBK::Unit, IBK::Flag, IBK::Parameter, IBK::IntPara, IBK::Path, IBK::Color,
#                  IBK::rectangle<T>, IBK::cuboid<T>, IBKMK::Vector3D
#
# IBK::Parameter is shown with the stored value (member 'value', base SI unit) followed by the
# value converted to the IO unit: "<name>: <value> (<value in IO unit> <IO_unit>)",
# e.g. "Temperature: 293.15 (20 C)". Parameters without unit are shown as "<name>: <value>".
#
# Unit names and parameter value conversion are computed from the unit table
# read directly from the process memory (IBK::UnitList::instance()::theList),
# hence no inferior function calls are needed (works also with core dumps and
# when "Use debugging helpers with inferior calls" is disabled). Only if the
# unit table cannot be read, inferior calls are attempted as fallback.
#
############################################################################

import math

from dumper import Children, SubItem
from utils import TypeCode
from stdtypes import qdump__std__string


# Maximum string length to read - protects against uninitialized/garbage strings.
IBK_MAX_STRING_LENGTH = 10000

# Unit conversion operations, see IBK::UnitList::UnitOperations
IBK_OP_NONE, IBK_OP_ADD, IBK_OP_SUB, IBK_OP_MUL, IBK_OP_DIV, IBK_OP_SPECIAL = range(6)


def ibk_std_string(d, value):
    """Returns the content of a std::string (libstdc++ layout) as python string."""
    try:
        data = value["_M_dataplus"]["_M_p"].pointer()
        size = int(value["_M_string_length"].integer())
    except Exception:
        (data, size) = value.split("pI")
    if size == 0:
        return ""
    if size < 0 or size > IBK_MAX_STRING_LENGTH:
        raise RuntimeError("invalid std::string size %d" % size)
    return bytes(d.readRawMemory(data, size)).decode("utf-8", "replace")


def ibk_put_text(d, text):
    d.putValue(d.hexencode(text), "utf8:1:1")


def ibk_float(value):
    # floatingPoint() returns a str for native gdb values and a float otherwise
    v = value.floatingPoint()
    try:
        return float(v)
    except ValueError:
        # gdb formats NaN as e.g. "nan(0x8000000000000)" or "-nan(0x...)"
        s = str(v).strip().lower()
        if "nan" in s:
            return float("nan")
        if "inf" in s:
            return float("-inf") if s.startswith("-") else float("inf")
        raise


def ibk_format_number(v):
    return "%.10g" % v


def ibk_number_text(value):
    """Formats a numeric member (integral or floating point type, e.g. template argument T)."""
    try:
        if value.type.code == TypeCode.Float:
            return ibk_format_number(ibk_float(value))
    except Exception:
        pass
    try:
        return str(value.integer())
    except Exception:
        return ibk_format_number(ibk_float(value))


# ---------------------------------------------------------------------------
# Unit table (cached)
# ---------------------------------------------------------------------------

# Cache for the unit table: key identifies the list in memory, table maps
# unit id -> (name, base_id, factor, operation)
ibk_unit_table_cache = {"key": None, "table": None}


def ibk_unit_list_address(d):
    """Returns the address of the static IBK::UnitList instance or None."""
    symbol = "'IBK::UnitList::instance()::theList'"
    # gdb: look up symbol directly (no inferior call, works also when inferior calls are disabled)
    try:
        import gdb
        v = gdb.parse_and_eval(symbol)
        return int(v.address)
    except Exception:
        pass
    # other debuggers: use dumper evaluation
    try:
        v = d.parseAndEvaluate("&" + symbol)
        if v is not None:
            return v.pointer()
    except Exception:
        pass
    return None


def ibk_unit_table(d):
    """Returns the unit table as dict id -> (name, base_id, factor, operation), or None if not available."""
    try:
        addr = ibk_unit_list_address(d)
        if addr is None or addr == 0:
            return None
        unitList = d.createValue(addr, "IBK::UnitList")
        stdList = unitList["list_"]
        header = stdList["_M_impl"]["_M_node"]
        size = int(header["_M_size"].integer())
        headerAddr = header.address()
        firstNode = d.extractPointer(headerAddr)
        if size <= 0 or size > 100000:
            return None  # list not yet initialized (or garbage)
        key = (addr, size, firstNode)
        if ibk_unit_table_cache["key"] == key:
            return ibk_unit_table_cache["table"]

        table = {}
        ptrSize = d.ptrSize()
        node = firstNode
        for i in range(size):
            if node == headerAddr or node == 0:
                break
            # _List_node<T*>: [next][prev][T* data]
            dataPtr = d.extractPointer(node + 2 * ptrSize)
            ud = d.createValue(dataPtr, "IBK::UnitData")
            table[int(ud["id_"].integer())] = (
                ibk_std_string(d, ud["name_"]),
                int(ud["base_id_"].integer()),
                ibk_float(ud["factor_"]),
                int(ud["operation_"].integer()))
            node = d.extractPointer(node)

        ibk_unit_table_cache["key"] = key
        ibk_unit_table_cache["table"] = table
        return table
    except Exception:
        return None


def ibk_convert_from_base_unit(val, unitData):
    """Converts value 'val' given in base unit to the unit 'unitData' (tuple from unit table).
    Mirrors IBK::UnitList::convert(base unit -> target unit). Returns None if conversion fails."""
    (name, base_id, factor, op) = unitData
    if op == IBK_OP_NONE:
        return val
    if op == IBK_OP_ADD:
        return val + factor
    if op == IBK_OP_SUB:
        return val - factor
    if op == IBK_OP_MUL:
        return val * factor
    if op == IBK_OP_DIV:
        return None if factor == 0 else val / factor
    if op == IBK_OP_SPECIAL:
        try:
            if name == "sqrt(s)":
                return math.sqrt(val)
            if name == "sqrt(h)":
                return math.sqrt(val / 3600.0)
            logFactors = {"log(kg/m3)": 1, "log(g/m3)": 1e3, "log(mg/m3)": 1e6, "log(µg/m3)": 1e9}
            if name in logFactors:
                return math.log10(val * logFactors[name])
        except (ValueError, ZeroDivisionError):
            return None
    return None


# ---------------------------------------------------------------------------
# IBK::Unit
# ---------------------------------------------------------------------------

def ibk_unit_id(unit):
    return int(unit["m_id"].integer())


def ibk_unit_name(d, unit, table=None):
    """Returns the name of an IBK::Unit, or None if it cannot be determined.
    The unit id is the only reliable information. The member m_name (only present with
    IBK_ENABLE_UNIT_NAME) may be empty (default constructed unit) or stale (after clear())."""
    unitId = ibk_unit_id(unit)
    if table is None:
        table = ibk_unit_table(d)
    if table is not None and unitId in table:
        return table[unitId][0]
    if unitId == 0:
        return "undefined"
    # with IBK_ENABLE_UNIT_NAME the name is stored in the object itself
    try:
        name = ibk_std_string(d, unit["m_name"])
        if len(name) != 0:
            return name
    except Exception:
        pass
    # last resort: ask the UnitList (requires inferior calls and a running process)
    try:
        addr = unit.address()
        if addr is None:
            return None
        res = d.parseAndEvaluate("((IBK::Unit*)0x%x)->name().c_str()" % addr)
        if res is None:
            return None
        return d.extractCString(res.pointer()).decode("utf-8", "replace")
    except Exception:
        return None


def qdump__IBK__Unit(d, value):
    unitId = ibk_unit_id(value)
    unitName = ibk_unit_name(d, value)
    if unitName is None:
        unitName = "<unit id %d>" % unitId
    ibk_put_text(d, unitName)
    d.putNumChild(1)
    if d.isExpanded():
        with Children(d):
            d.putSubItem("m_id", value["m_id"])
            try:
                d.putSubItem("m_name", value["m_name"])
            except Exception:
                pass  # IBK_ENABLE_UNIT_NAME not set


# ---------------------------------------------------------------------------
# IBK::Parameter
# ---------------------------------------------------------------------------

def qdump__IBK__Parameter(d, value):
    # displays "<name>: <value> (<value in IO unit> <IO_unit>)"
    # <value> is the member 'value' (base SI unit), converted to IO_unit for the part in brackets
    name = ibk_std_string(d, value["name"])
    siValue = ibk_float(value["value"])
    unit = value["IO_unit"]
    unitId = ibk_unit_id(unit)

    if len(name) == 0 and unitId == 0 and siValue == 0:
        text = "<empty>"
    else:
        label = name if len(name) != 0 else "<no name>"
        if unitId == 0:
            # no unit: value is shown as is
            text = "%s: %s" % (label, ibk_format_number(siValue))
        else:
            table = ibk_unit_table(d)
            convValue = None
            if table is not None and unitId in table:
                unitData = table[unitId]
                unitName = unitData[0]
                convValue = ibk_convert_from_base_unit(siValue, unitData)
            else:
                unitName = ibk_unit_name(d, unit, table)
                # fallback: inferior call (requires get_value() to be emitted in the binary)
                addr = value.address()
                if addr is not None:
                    try:
                        res = d.parseAndEvaluate("((IBK::Parameter*)0x%x)->get_value()" % addr)
                        if res is not None:
                            convValue = ibk_float(res)
                    except Exception:
                        convValue = None
            if unitName is None:
                unitName = "<unit id %d>" % unitId

            if convValue is not None:
                text = "%s: %s (%s %s)" % (label, ibk_format_number(siValue),
                                           ibk_format_number(convValue), unitName)
            else:
                # conversion not possible - show IO unit only
                text = "%s: %s (IO-Unit: %s)" % (label, ibk_format_number(siValue), unitName)

    ibk_put_text(d, text)
    d.putNumChild(3)
    if d.isExpanded():
        with Children(d):
            d.putSubItem("name", value["name"])
            d.putSubItem("value", value["value"])
            d.putSubItem("IO_unit", unit)


# ---------------------------------------------------------------------------
# IBK::IntPara
# ---------------------------------------------------------------------------

def qdump__IBK__IntPara(d, value):
    # displays "<name>: <value>", or "<empty>" for default constructed/cleared parameters
    name = ibk_std_string(d, value["name"])
    intValue = int(value["value"].integer())
    if len(name) == 0 and intValue == 0:
        text = "<empty>"
    else:
        label = name if len(name) != 0 else "<no name>"
        text = "%s: %d" % (label, intValue)
    ibk_put_text(d, text)
    d.putNumChild(2)
    if d.isExpanded():
        with Children(d):
            d.putSubItem("name", value["name"])
            d.putSubItem("value", value["value"])


# ---------------------------------------------------------------------------
# IBK::Flag
# ---------------------------------------------------------------------------

def qdump__IBK__Flag(d, value):
    # displays "<name> = true|false", or "<empty>" for undefined flags
    name = ibk_std_string(d, value["m_name"])
    state = int(value["m_state"].integer()) != 0
    if len(name) == 0:
        # empty name => flag is undefined, isEnabled() returns false regardless of m_state
        text = "<empty> (m_state = true)" if state else "<empty>"
    else:
        text = "%s = %s" % (name, "true" if state else "false")
    ibk_put_text(d, text)
    d.putNumChild(2)
    if d.isExpanded():
        with Children(d):
            d.putSubItem("m_name", value["m_name"])
            d.putSubItem("m_state", value["m_state"])


# ---------------------------------------------------------------------------
# IBK::Path
# ---------------------------------------------------------------------------

def qdump__IBK__Path(d, value):
    qdump__std__string(d, value["m_path"])


# ---------------------------------------------------------------------------
# IBK::Color
# ---------------------------------------------------------------------------

def qdump__IBK__Color(d, value):
    # displays the color in HTML notation: "#rrggbb" if fully opaque (alpha = 255),
    # otherwise "#aarrggbb" (same as IBK::Color::toHtmlString()/fromHtml()).
    # A non-empty m_name is appended in parentheses.
    r = int(value["m_red"].integer())
    g = int(value["m_green"].integer())
    b = int(value["m_blue"].integer())
    a = int(value["m_alpha"].integer())
    if any(c < 0 or c > 255 for c in (r, g, b, a)):
        text = "<invalid: r=%d g=%d b=%d a=%d>" % (r, g, b, a)
    elif a == 255:
        text = "#%02x%02x%02x" % (r, g, b)
    else:
        text = "#%02x%02x%02x%02x" % (a, r, g, b)
    try:
        name = ibk_std_string(d, value["m_name"])
        if len(name) != 0:
            text += "  (%s)" % name
    except Exception:
        pass
    ibk_put_text(d, text)
    d.putNumChild(5)
    if d.isExpanded():
        with Children(d):
            d.putSubItem("m_name", value["m_name"])
            d.putSubItem("m_red", value["m_red"])
            d.putSubItem("m_green", value["m_green"])
            d.putSubItem("m_blue", value["m_blue"])
            d.putSubItem("m_alpha", value["m_alpha"])


# ---------------------------------------------------------------------------
# IBK::rectangle<T>
# ---------------------------------------------------------------------------

def qdump__IBK__rectangle(d, value):
    # displays "[<left>, <top>] - [<right>, <bottom>]" (as rectangle::formattedString())
    members = ("left", "top", "right", "bottom")
    v = [ibk_number_text(value[m]) for m in members]
    ibk_put_text(d, "[%s, %s] - [%s, %s]" % tuple(v))
    d.putNumChild(len(members))
    if d.isExpanded():
        with Children(d):
            for m in members:
                d.putSubItem(m, value[m])


# ---------------------------------------------------------------------------
# IBK::cuboid<T>
# ---------------------------------------------------------------------------

def qdump__IBK__cuboid(d, value):
    # displays "[<left>, <top>, <back>] - [<right>, <bottom>, <front>]" (as cuboid::formattedString())
    v = [ibk_number_text(value[m]) for m in ("left", "top", "back", "right", "bottom", "front")]
    ibk_put_text(d, "[%s, %s, %s] - [%s, %s, %s]" % tuple(v))
    members = ("left", "top", "right", "bottom", "back", "front")
    d.putNumChild(len(members))
    if d.isExpanded():
        with Children(d):
            for m in members:
                d.putSubItem(m, value[m])


# ---------------------------------------------------------------------------
# IBKMK::Vector3D
# ---------------------------------------------------------------------------

def qdump__IBKMK__Vector3D(d, value):
    ibk_put_text(d, '[{}, {}, {}]'.format(value["m_x"].value(), value["m_y"].value(), value["m_z"].value()))
