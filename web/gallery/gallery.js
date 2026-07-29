const container = document.querySelector("#examples");
const search = document.querySelector("#search");
const count = document.querySelector("#count");

const response = await fetch("./manifest.json");
if (!response.ok) {
  throw new Error(`Could not load example manifest: ${response.status}`);
}
const manifest = await response.json();

function render(query = "") {
  const normalized = query.trim().toLowerCase();
  const examples = manifest.examples.filter((example) => [
    example.name,
    example.path,
    example.description,
    example.visualization,
    ...(example.requirements ?? [])
  ].join(" ").toLowerCase().includes(normalized));

  count.textContent = `${examples.length} recorded C++ example${examples.length === 1 ? "" : "s"}`;
  container.replaceChildren(...examples.map((example) => {
    const article = document.createElement("article");
    article.innerHTML = `
      <div class="card-heading">
        <span class="status">${example.visualization}</span>
        <code>${example.path}</code>
      </div>
      <h2>${example.name.replaceAll("_", " ")}</h2>
      <p>${example.description}</p>
      <div class="actions">
        <a class="primary" href="./examples/${example.name}/">Open visualization</a>
        <a href="${example.library}">Template details</a>
        <a href="./examples/${example.name}/main.cpp">Generated source</a>
      </div>
    `;
    return article;
  }));
}

search.addEventListener("input", () => render(search.value));
render();
