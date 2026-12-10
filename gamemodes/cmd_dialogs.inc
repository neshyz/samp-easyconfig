/*
    /cfg [ruta]: ver y editar configuraciones en el juego (Pawn.CMD + easyDialog). Requiere /rcon login.

    - Sin ruta: lista los archivos abiertos.
    - "archivo" o "archivo.clave": muestra los campos de esa configuracion. Un objeto se abre como otra
      configuracion; un valor abre un dialogo para editarlo.
    - "archivo.clave.campo" donde campo es un valor: abre directo el dialogo para editarlo.

    No crea archivos ni objetos (para eso, los comandos RCON cfg_create y cfg_set).
*/

#define COLOR_CFG_INFO      (0x33CCFFFF)
#define COLOR_CFG_ERROR     (0xFF6347FF)

// largo maximo de un valor en la tabla; los mas largos se cortan con "..."
#define CFG_DIALOG_VALUE_LEN    (40)

// configuracion que muestra el dialogo de cada jugador, y campo que esta editando
static Config:s_DialogConfig[MAX_PLAYERS] = {INVALID_CONFIG, ...};
static s_DialogField[MAX_PLAYERS][CMD_MAX_FIELD];
static CFG_TYPE:s_DialogFieldType[MAX_PLAYERS];


static ShowConfigError(playerid, const message[])
{
    new string[144];
    format(string, sizeof(string), "[cfg] %s", message);
    SendClientMessage(playerid, COLOR_CFG_ERROR, string);
}

// los valores van en una tabla: tabs y saltos de linea romperian las columnas
static SanitizeCell(text[], const maxlen)
{
    for(new i; text[i] != EOS; i++) {
        if(text[i] == '\t' || text[i] == '\n' || text[i] == '\r') {
            text[i] = ' ';
        }
    }

    if(strlen(text) > maxlen) {
        text[maxlen - 3] = EOS;
        strcat(text, "...", maxlen + 1);
    }
}

// lista de archivos abiertos (configuraciones sin padre)
static ShowOpenFiles(playerid)
{
    // static: un buffer asi de grande en la pila desborda la pila del AMX
    static info[2048];
    new name[MAX_CONFIG_FILE_NAME], count;

    info[0] = EOS;

    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!cfg_IsValid(i) || cfg_GetParent(i) != INVALID_CONFIG) {
            continue;
        }

        cfg_GetName(i, name);
        strcat(info, name);
        strcat(info, "\n");
        count++;
    }

    if(count == 0) {
        ShowConfigError(playerid, "No hay archivos abiertos. Uso: /cfg <archivo o archivo.clave.campo>");
        return;
    }

    Dialog_Show(playerid, CfgFiles, DIALOG_STYLE_LIST, "Configuraciones abiertas", info, "Abrir", "Cerrar");
}

// tabla con los campos de una configuracion. con padre, la primera fila vuelve atras.
static ShowConfig(playerid, Config:config)
{
    // static: un buffer asi de grande en la pila desborda la pila del AMX
    static info[4096];
    info = "Campo\tTipo\tValor\n";

    new
        line[CMD_MAX_FIELD + CFG_DIALOG_VALUE_LEN + 16],
        field[CMD_MAX_FIELD],
        type[8],
        value[CMD_MAX_VALUE],
        caption[64],
        count = cfg_GetFieldCount(config)
    ;

    s_DialogConfig[playerid] = config;

    if(cfg_GetParent(config) != INVALID_CONFIG) {
        strcat(info, "..\t\t(volver)\n");
    }

    for(new i; i < count; i++) {
        cfg_GetFieldName(config, i, field);
        Cmd_TypeName(cfg_GetFieldType(config, field), type);
        Cmd_FormatValue(config, field, value);
        SanitizeCell(value, CFG_DIALOG_VALUE_LEN);

        format(line, sizeof(line), "%s\t%s\t%s\n", field, type, value);

        // un dialogo tiene un tope de texto: los campos que no entran no se muestran
        if(strlen(info) + strlen(line) >= sizeof(info) - 16) {
            strcat(info, "(...)\t\t\n");
            break;
        }
        strcat(info, line);
    }

    if(count == 0) {
        strcat(info, "(vacio)\t\t\n");
    }

    Cmd_GetFullName(config, caption);
    Dialog_Show(playerid, CfgView, DIALOG_STYLE_TABLIST_HEADERS, caption, info, "Abrir", "Cerrar");
}

// dialogo para editar un valor. `error` va arriba del texto (por ejemplo, despues de un valor invalido).
static ShowEditField(playerid, Config:config, const field[], const error[] = "")
{
    new
        CFG_TYPE:type = cfg_GetFieldType(config, field),
        caption[64],
        typeName[8],
        value[CMD_MAX_VALUE],
        info[CMD_MAX_VALUE + 160]
    ;

    // `field` puede ser el mismo s_DialogField[playerid] (al reabrir tras un valor invalido): se copia antes de vaciarlo
    new fieldCopy[CMD_MAX_FIELD];
    strcat(fieldCopy, field);

    s_DialogConfig[playerid] = config;
    s_DialogFieldType[playerid] = type;
    s_DialogField[playerid] = fieldCopy;

    Cmd_GetFullName(config, caption);
    strcat(caption, ".");
    strcat(caption, field);

    Cmd_FormatValue(config, field, value);

    if(type == CFG_TYPE_BOOL) {
        format(info, sizeof(info), "true%s\nfalse%s", !strcmp(value, "true") ? (" (actual)") : (""), !strcmp(value, "false") ? (" (actual)") : (""));
        Dialog_Show(playerid, CfgEditBool, DIALOG_STYLE_LIST, caption, info, "Guardar", "Volver");
        return;
    }

    Cmd_TypeName(type, typeName);
    format(info, sizeof(info), "%s{FFFFFF}Tipo: %s\nValor actual: %s\n\nNuevo valor:", error, typeName, value);
    Dialog_Show(playerid, CfgEdit, DIALOG_STYLE_INPUT, caption, info, "Guardar", "Volver");
}

// abre un campo de `config`: un objeto se muestra como configuracion, un valor se edita
static OpenField(playerid, Config:config, const field[])
{
    switch(cfg_GetFieldType(config, field)) {
        case CFG_TYPE_OBJECT: {
            new Config:child;
            if(cfg_GetNode(config, field, child, false)) {
                ShowConfig(playerid, child);
            } else {
                // cfg_GetNode limita el largo de la clave a MAX_CONFIG_FILE_NAME
                ShowConfigError(playerid, "No se pudo abrir el objeto (clave demasiado larga?).");
                ShowConfig(playerid, config);
            }
        }
        case CFG_TYPE_INT, CFG_TYPE_FLOAT, CFG_TYPE_BOOL, CFG_TYPE_STRING: {
            ShowEditField(playerid, config, field);
        }
        case CFG_TYPE_ARRAY, CFG_TYPE_NULL: {
            ShowConfigError(playerid, "Los arrays y null no se pueden editar desde el dialogo.");
            ShowConfig(playerid, config);
        }
        default: {
            ShowConfigError(playerid, "El campo ya no existe.");
            ShowConfig(playerid, config);
        }
    }
}

// "archivo.clave": configuracion; "archivo.clave.campo": si campo es un valor, se edita
static OpenPath(playerid, const path[])
{
    new Config:config = Cmd_ResolvePath(path, false, true);
    if(config != INVALID_CONFIG) {
        ShowConfig(playerid, config);
        return;
    }

    // no es una configuracion: todo hasta el ultimo punto tiene que serlo, y lo de despues un campo
    new dot = -1, len = strlen(path);
    for(new i = len - 1; i >= 0; i--) {
        if(path[i] == '.') {
            dot = i;
            break;
        }
    }

    if(dot <= 0 || dot == len - 1) {
        ShowConfigError(playerid, "No existe esa configuracion.");
        return;
    }

    new parent[CMD_MAX_PATH], field[CMD_MAX_FIELD];
    strmid(parent, path, 0, dot);
    strmid(field, path, dot + 1, len);

    config = Cmd_ResolvePath(parent, false, true);
    if(config == INVALID_CONFIG) {
        ShowConfigError(playerid, "No existe esa configuracion.");
        return;
    }

    if(!cfg_HasField(config, field)) {
        ShowConfigError(playerid, "No existe ese campo.");
        return;
    }

    OpenField(playerid, config, field);
}


cmd:cfg(playerid, params[])
{
    if(!IsPlayerAdmin(playerid)) {
        ShowConfigError(playerid, "Necesitas iniciar sesion en RCON (/rcon login).");
        return 1;
    }

    if(isnull(params)) {
        ShowOpenFiles(playerid);
    } else {
        OpenPath(playerid, params);
    }
    return 1;
}

Dialog:CfgFiles(playerid, response, listitem, inputtext[])
{
    if(response) {
        // inputtext es el nombre de la fila elegida
        OpenPath(playerid, inputtext);
    }
    return 1;
}

Dialog:CfgView(playerid, response, listitem, inputtext[])
{
    new Config:config = s_DialogConfig[playerid];

    if(!response) {
        return 1;
    }

    if(!cfg_IsValid(config)) {
        ShowConfigError(playerid, "La configuracion se cerro.");
        return 1;
    }

    // fila "..": vuelve a la configuracion padre
    new Config:parent = cfg_GetParent(config);
    if(parent != INVALID_CONFIG) {
        if(listitem == 0) {
            ShowConfig(playerid, parent);
            return 1;
        }
        listitem--;
    }

    // "(vacio)" o "(...)": no son campos
    new field[CMD_MAX_FIELD];
    if(!cfg_GetFieldName(config, listitem, field)) {
        ShowConfig(playerid, config);
        return 1;
    }

    OpenField(playerid, config, field);
    return 1;
}

Dialog:CfgEdit(playerid, response, listitem, inputtext[])
{
    new Config:config = s_DialogConfig[playerid];

    if(!cfg_IsValid(config)) {
        ShowConfigError(playerid, "La configuracion se cerro.");
        return 1;
    }

    if(!response) {
        ShowConfig(playerid, config);
        return 1;
    }

    // easyDialog manda "\1" cuando el texto esta vacio
    new value[CMD_MAX_VALUE];
    if(!isnull(inputtext)) {
        strcat(value, inputtext);
    }

    if(!Cmd_IsValidValue(s_DialogFieldType[playerid], value)) {
        ShowEditField(playerid, config, s_DialogField[playerid], "{FF6347}Valor invalido.\n\n");
        return 1;
    }

    if(!Cmd_SetValue(config, s_DialogField[playerid], s_DialogFieldType[playerid], value)) {
        ShowConfigError(playerid, "No se pudo guardar (ver la consola).");
    }

    ShowConfig(playerid, config);
    return 1;
}

Dialog:CfgEditBool(playerid, response, listitem, inputtext[])
{
    new Config:config = s_DialogConfig[playerid];

    if(!cfg_IsValid(config)) {
        ShowConfigError(playerid, "La configuracion se cerro.");
        return 1;
    }

    if(response && !cfg_SetBool(config, s_DialogField[playerid], listitem == 0)) {
        ShowConfigError(playerid, "No se pudo guardar (ver la consola).");
    }

    ShowConfig(playerid, config);
    return 1;
}
