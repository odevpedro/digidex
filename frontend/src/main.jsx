import React, { useEffect, useMemo, useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Search, Server, Sparkles } from 'lucide-react';
import './styles.css';

const API_BASE = import.meta.env.VITE_API_BASE_URL || 'http://localhost:8080';

function normalizeDigimonResponse(payload) {
  if (Array.isArray(payload)) return payload;
  if (Array.isArray(payload?.content)) return payload.content;
  if (Array.isArray(payload?.digimons)) return payload.digimons;
  return [];
}

function getImage(digimon) {
  if (digimon.image) return digimon.image;
  if (digimon.img) return digimon.img;
  if (Array.isArray(digimon.images) && digimon.images[0]?.href) return digimon.images[0].href;
  return '';
}

function getLevels(digimon) {
  if (typeof digimon.level === 'string') return digimon.level;
  if (Array.isArray(digimon.levels)) {
    return digimon.levels.map((level) => level.level || level.name).filter(Boolean).join(', ');
  }
  return 'Nivel desconhecido';
}

function getAttributes(digimon) {
  if (typeof digimon.attribute === 'string') return digimon.attribute;
  if (Array.isArray(digimon.attributes)) {
    return digimon.attributes.map((attribute) => attribute.attribute || attribute.name).filter(Boolean).join(', ');
  }
  return 'Atributo nao informado';
}

function DigimonCard({ digimon }) {
  const image = getImage(digimon);

  return (
    <article className="digimon-card">
      <div className="portrait">
        {image ? <img src={image} alt={digimon.name} loading="lazy" /> : <Sparkles size={44} />}
      </div>
      <div className="card-body">
        <h2>{digimon.name}</h2>
        <dl>
          <div>
            <dt>Nivel</dt>
            <dd>{getLevels(digimon)}</dd>
          </div>
          <div>
            <dt>Atributo</dt>
            <dd>{getAttributes(digimon)}</dd>
          </div>
        </dl>
      </div>
    </article>
  );
}

function App() {
  const [name, setName] = useState('Agumon');
  const [level, setLevel] = useState('');
  const [digimons, setDigimons] = useState([]);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState('');
  const [backendStatus, setBackendStatus] = useState('checando');

  const query = useMemo(() => {
    const params = new URLSearchParams();
    if (name.trim()) params.set('name', name.trim());
    if (level) params.set('level', level);
    params.set('pageSize', '24');
    return params.toString();
  }, [name, level]);

  useEffect(() => {
    fetch(`${API_BASE}/api/health`)
      .then((response) => {
        if (!response.ok) throw new Error('offline');
        setBackendStatus('online');
      })
      .catch(() => setBackendStatus('offline'));
  }, []);

  async function searchDigimon(event) {
    event?.preventDefault();
    setLoading(true);
    setError('');

    try {
      const response = await fetch(`${API_BASE}/api/digimon?${query}`);
      const payload = await response.json();
      if (!response.ok) {
        throw new Error(payload.error || 'Falha ao buscar Digimon');
      }
      setDigimons(normalizeDigimonResponse(payload));
    } catch (err) {
      setDigimons([]);
      setError(err.message);
    } finally {
      setLoading(false);
    }
  }

  useEffect(() => {
    searchDigimon();
  }, []);

  return (
    <main className="app-shell">
      <section className="toolbar">
        <div>
          <p className="eyebrow">DAPI + backend C</p>
          <h1>Digidex</h1>
        </div>
        <div className={`status ${backendStatus}`}>
          <Server size={18} />
          <span>{backendStatus}</span>
        </div>
      </section>

      <form className="search-panel" onSubmit={searchDigimon}>
        <label>
          Nome
          <input value={name} onChange={(event) => setName(event.target.value)} placeholder="Agumon" />
        </label>
        <label>
          Nivel
          <select value={level} onChange={(event) => setLevel(event.target.value)}>
            <option value="">Todos</option>
            <option value="Fresh">Fresh</option>
            <option value="In Training">In Training</option>
            <option value="Rookie">Rookie</option>
            <option value="Champion">Champion</option>
            <option value="Ultimate">Ultimate</option>
            <option value="Mega">Mega</option>
          </select>
        </label>
        <button type="submit" disabled={loading}>
          <Search size={18} />
          <span>{loading ? 'Buscando' : 'Buscar'}</span>
        </button>
      </form>

      {error && <p className="error">{error}</p>}

      <section className="results">
        {digimons.map((digimon) => (
          <DigimonCard key={`${digimon.id || digimon.name}-${getImage(digimon)}`} digimon={digimon} />
        ))}
        {!loading && !error && digimons.length === 0 && <p className="empty">Nenhum Digimon encontrado.</p>}
      </section>
    </main>
  );
}

createRoot(document.getElementById('root')).render(<App />);
