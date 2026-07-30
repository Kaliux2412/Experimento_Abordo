-- anchos_tabla.lua — filtro de pandoc para que las tablas no se desborden.
--
-- Sin este filtro pandoc genera columnas LaTeX de tipo 'l' (ancho natural):
-- el texto de una celda larga no corta linea y se sale de la pagina. Aqui se
-- calcula un ancho relativo por columna a partir de su contenido mas largo,
-- lo que hace que pandoc emita columnas 'p{}' y el texto se acomode solo.

local ANCHO_MAX = 55   -- caracteres; techo para que una columna larga no aplaste al resto
local ANCHO_MIN = 4    -- piso para columnas como "Cant" o "#"

function Table(tbl)
  local ncol = #tbl.colspecs
  if ncol == 0 then return tbl end

  local ancho = {}
  for i = 1, ncol do ancho[i] = 0 end

  local function medir(fila)
    for i, celda in ipairs(fila.cells) do
      if i <= ncol then
        -- la celda mas larga manda, pero se mide por linea: un salto de linea
        -- dentro de la celda no deberia inflar la columna
        local texto = pandoc.utils.stringify(celda)
        local largo = 0
        for linea in (texto .. "\n"):gmatch("([^\n]*)\n") do
          if #linea > largo then largo = #linea end
        end
        if largo > ancho[i] then ancho[i] = largo end
      end
    end
  end

  for _, f in ipairs(tbl.head.rows) do medir(f) end
  for _, cuerpo in ipairs(tbl.bodies) do
    for _, f in ipairs(cuerpo.body) do medir(f) end
  end

  local total = 0
  for i = 1, ncol do
    if ancho[i] > ANCHO_MAX then ancho[i] = ANCHO_MAX end
    if ancho[i] < ANCHO_MIN then ancho[i] = ANCHO_MIN end
    total = total + ancho[i]
  end

  for i = 1, ncol do
    tbl.colspecs[i][2] = ancho[i] / total
  end
  return tbl
end
