import sys

ALPHABET = ['a', 'b', 'c', 'd']

def configuracion_parse(path):
    states = []
    start = None
    accept = set()
    transitions = {}

    with open(path, 'r', encoding='utf-8') as f:
        lines = [ln.rstrip('\n') for ln in f]

    mode = None
    for raw in lines:
        line = raw.strip()
        if not line or line.startswith('#'):
            continue
        if line.lower().startswith('states:'):
            mode = 'states'
            parts = line.split(':', 1)[1].strip()
            if parts:
                states = parts.split()
            continue
        if line.lower().startswith('start:'):
            mode = 'start'
            start = line.split(':', 1)[1].strip()
            continue
        if line.lower().startswith('accept:'):
            mode = 'accept'
            parts = line.split(':', 1)[1].strip()
            if parts:
                accept = set(parts.split())
            continue
        if line.lower().startswith('transitions:'):
            mode = 'transitions'
            continue

        if mode == 'states':
            parts = line.split()
            states.extend(parts)
        elif mode == 'start':
            if not start:
                start = line.split()[0]
        elif mode == 'accept':
            parts = line.split()
            for p in parts:
                accept.add(p)
        elif mode == 'transitions':
            parts = line.split()
            if len(parts) >= 3:
                s_from = parts[0]
                symbol = parts[1]
                s_to = parts[2]
                if symbol not in ALPHABET:
                    raise ValueError(f"Simbolo invalido en transiciones: '{symbol}'. Solo {ALPHABET}")
                transitions.setdefault(s_from, {})[symbol] = s_to
    if not states:
        raise ValueError("No se definieron estados en Conf.txt.")
    if start is None:
        raise ValueError("No se definio estado inicial.")
    if start not in states:
        raise ValueError(f"Estado inicial '{start}' no esta entre los estados: {states}")
    return states, ALPHABET, start, accept, transitions

def run(s, start, accept, transitions):
    if start is None:
        return False, "estado inicial no definido"
    cur = start
    print(f"\nProcesando la cadena: '{s}'")
    print(f"Estado inicial: {cur}")

    for i, ch in enumerate(s):
        sym = ch
        if sym not in ALPHABET:
            print(f" Simbolo '{sym}' no pertenece al alfabeto {ALPHABET} = RECHAZAR")
            return False, f"Simbolo invalido '{sym}'"
        if cur not in transitions or sym not in transitions[cur]:
            print(f"No hay transicion desde {cur} con '{sym}' : RECHAZAR")
            return False, f"No hay transicion desde {cur} con '{sym}'"
        nxt = transitions[cur][sym]
        print(f" Paso {i}: {cur}  {sym}   {nxt}")
        cur = nxt

    if cur in accept:
        print(f"Cadena aceptada (estado final: {cur} es de aceptacion).")
        return True, None
    else:
        print(f"Cadena rechazada (estado final: {cur} no es de aceptacion).")
        return False, None

def main(conf_path, cadenas_path):
    states, alphabet, start, accept, transitions = configuracion_parse(conf_path)

    with open(cadenas_path, 'r', encoding='utf-8') as f:
        for ln in f:
            s = ln.strip()
            if not s:
                continue
            accepted, err = run(s, start, accept, transitions)
            if err:
                print(f"{s}: RECHAZAR ({err})")
            else:
                print(f"{s}: {'ACEPTAR' if accepted else 'RECHAZAR'}")

if __name__ == '__main__':
    if len(sys.argv) != 3:
        print("Uso: python AFD.py <config.txt> <cadenas.txt>")
        sys.exit(1)
    main(sys.argv[1], sys.argv[2])
