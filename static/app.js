const API = "/api/users";

async function loadUsers() {
  const res = await fetch(API);
  const users = await res.json();
  const tbody = document.querySelector("#users tbody");
  tbody.innerHTML = "";
  for (const u of users) {
    const tr = document.createElement("tr");
    tr.innerHTML = `
      <td>${u.id}</td>
      <td>${u.name ?? ""}</td>
      <td>${u.email ?? ""}</td>
      <td><button data-id="${u.id}" class="delete">Delete</button></td>
    `;
    tbody.appendChild(tr);
  }
}

document.querySelector("#create-form").addEventListener("submit", async (ev) => {
  ev.preventDefault();
  const form = ev.currentTarget;
  const payload = Object.fromEntries(new FormData(form).entries());
  const res = await fetch(API, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  const msg = document.querySelector("#message");
  if (res.ok) {
    msg.textContent = "Added.";
    await loadUsers();
  } else {
    msg.textContent = `Error: ${res.status}`;
  }
});

document.querySelector("#users tbody").addEventListener("click", async (ev) => {
  const btn = ev.target.closest("button.delete");
  if (!btn) return;
  await fetch(`${API}/${btn.dataset.id}`, { method: "DELETE" });
  await loadUsers();
});

loadUsers();
